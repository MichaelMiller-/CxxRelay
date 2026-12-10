---
title: JSON & Schema
---

# JSON & Schema

`Value` is the intermediate form between C++ objects, JSON data, and AI tools.

## Serialization

```cpp
#include <cxxrelay/json.h>

using namespace CxxRelay;

Value request = parse_json(R"({"query":"report"})");
std::string encoded = to_json(request);
```

The parser and writer handle nested arrays and objects and preserve supported 64-bit integer values within the C++
process.

## Method argument schemas

Registered parameter metadata can be expressed as JSON Schema (Draft 2020-12). For example:

```json
{
  "type": "object",
  "properties": {
    "query": {
      "type": "string"
    }
  },
  "required": [
    "query"
  ],
  "additionalProperties": false
}
```

Schemas support structured and nested registered types via definitions and references. `std::optional<T>` currently maps
to a nullable value, **not** an omitted property.

!!! note "Schema is not the only validation step"
The dispatcher validates the supported argument shapes and the invoker performs the final C++ conversion. CxxRelay does
not currently implement a general-purpose validator for every JSON Schema keyword.

!!! warning "Large integers in JavaScript"
Browser `Number` values cannot represent every 64-bit integer exactly. For large identifiers, use an explicitly designed
string-based contract where required.

## Property Access in JSON Schema

The JSON Schema generator includes registered fields and properties when describing C++ structures.

Read-only properties are annotated automatically using the `readOnly` keyword.

### Example

Given the following registration:

```cpp
registry.type<Document>("Document")
    .property("title",
        &Document::getTitle,
        &Document::setTitle)
    .property("titleLength",
        &Document::getTitleLength);
```

The generated object schema contains:

```json
{
  "type": "object",
  "properties": {
    "title": {
      "type": "string"
    },
    "titleLength": {
      "type": "integer",
      "minimum": 0,
      "readOnly": true
    }
  },
  "required": [
    "title"
  ],
  "additionalProperties": false
}
```

The `titleLength` property is available when serializing a `Document` but is not required when constructing one from
JSON.

### Deserialization Rules

- Writable properties must be supplied.
- Read-only properties may be omitted.
- Read-only values supplied in the input are ignored.
- Unknown property names are rejected.
- Writable values are converted through the registered type codecs.

!!! info "JSON Schema semantics"
The JSON Schema `readOnly` keyword is an annotation, not an access-control mechanism. Actual write restrictions are
enforced by the CxxRelay deserialization behavior.

!!! tip "AI tool integration"
For AI-generated input, read-only properties should ideally be excluded from input schemas entirely. This avoids
presenting calculated or protected properties as editable arguments.