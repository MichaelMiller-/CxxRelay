---
title: Reflection & Value
---

# Reflection & Value

## Data model

| Component                                  | Purpose                                                                                                    |
|--------------------------------------------|------------------------------------------------------------------------------------------------------------|
| `Value`                                    | Owning representation of null, Boolean, signed/unsigned 64-bit numbers, double, text, arrays, and objects. |
| `TypeRegistry`                             | Registry of explicitly described C++ types and methods.                                                    |
| `TypeDescriptor` / `FieldDescriptor`       | Names, type metadata, and registered fields.                                                               |
| `MethodDescriptor` / `ParameterDescriptor` | Method signatures, parameter ordering, and method metadata.                                                |
| `TypeShape`                                | Transport-neutral description of structured types for codecs and schemas.                                  |
| Invocation adapters                        | Convert `Value` arguments to typed C++ calls and results back to `Value`.                                  |

## Typical conversion

```mermaid
flowchart LR
    CPP[C++ object] --> REG[TypeRegistry]
    REG --> VAL[Value]
    VAL --> JSON[JSON]
    JSON --> VAL2[Value]
    VAL2 --> REG2[TypeRegistry]
    REG2 --> CPP2[C++ object]
```

## Design constraints

- Registration is explicit, not automatic full C++ language reflection. But with C++26 reflection there will many other
  possibilities.
- `Value` owns transportable data; it does **not** manage the lifetime of arbitrary live C++ objects.
- The current invoker accepts value-like arguments and `const T&`/`T&&` via decoded temporaries. Mutable `T&` parameters
  are not supported for transport invocation.
- Overloaded methods require explicit signature selection when their name is ambiguous.
- `const` and `noexcept` qualifiers are described, but C++ type qualifiers are **not** equivalent to application
  authorization policy.

!!! warning "No automatic rollback"
If an invoked C++ method modifies state before throwing, CxxRelay does not reverse that modification. Implement
transactional behavior in the host application.

## Properties and Access Semantics

CxxRelay supports two mechanisms for registering object data:

- **Fields:** Direct access to C++ data members.
- **Properties:** Indirect access through getter and optional setter functions.

Both are represented through `FieldDescriptor` and participate in the existing reflection infrastructure.

### Property Descriptors

A registered property provides a reader function and optionally a writer function.

```cpp
const auto* descriptor =
    registry.find<Document>();

const auto* property =
    descriptor->find_field("title");

if (property && property->writable()) {
    // Property supports deserialization.
}
```

The `writable()` method reports whether a registered field or property supports modification.

### Serialization Behavior

| Operation      | Writable property | Read-only property |
|----------------|-------------------|--------------------|
| `to_value()`   | Calls getter      | Calls getter       |
| `from_value()` | Calls setter      | Skipped            |
| Missing input  | Error             | Allowed            |
| JSON Schema    | Normal property   | `readOnly: true`   |

The registry performs type conversion through the existing `Value` codecs.

Getter return values are converted into independent `Value` instances. Reference-returning getters do not transfer
ownership of the original C++ object.

### Supported Accessors

- Const-compatible getters returning values or references.
- Setters accepting compatible value or reference parameters.
- Read-only properties without setters.
- Callable accessors such as suitable lambdas or function objects.

Setter functions in this interface return `void`.

!!! warning "Deserialization is not transactional"
Setters are invoked when values are restored. If a later setter fails, earlier changes to the object are not
automatically rolled back.

!!! note "Read-only does not mean authorization"
Property writability is reflection metadata. It does not replace the application-level permission checks performed when
exposing operations to AI systems.