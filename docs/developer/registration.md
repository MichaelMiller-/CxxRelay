---
title: Register C++ Interfaces
---

# Register C++ Interfaces

Existing structures and classes can be described **without modifying their source definitions**.

## Register fields

```cpp
#include <cxxrelay/core.h>

using namespace CxxRelay;

// existing user-code
struct Point3D {
    double x{}, y{}, z{};
};

TypeRegistry registry;
registry.type<Point3D>("Point3D")
    .field("x", &Point3D::x)
    .field("y", &Point3D::y)
    .field("z", &Point3D::z);

Point3D point{1.0, 2.0, 3.0};
auto data = registry.to_value(point);
Point3D restored = registry.from_value<Point3D>(data);
```

The registry can also describe nested registered structures, `std::vector<T>`, and `std::optional<T>`.

## Register methods

```cpp
// existing user-code
struct DocumentService {
    std::string search(std::string query) const {
        return "Found: " + query;
    }
};

registry.type<DocumentService>("DocumentService")
    .method("search", &DocumentService::search, {
        .parameter_names = {"query"},
        .description = "Search existing documents"
    });
```

A `MethodDescriptor` now carries the metadata needed to build schemas and perform controlled invocation.

!!! warning "Registration ≠ AI access"
A method in `TypeRegistry` is **not** automatically available to an LLM. It must also be explicitly published through
`ToolDispatcher::expose()`.

## Register Properties

CxxRelay supports registering properties through getter and setter functions. This allows existing C++ classes to expose
encapsulated data without changing their implementation.

A setter is optional, making it possible to define **read-only properties**.

### Example

Consider a class with private data and a calculated property:

```cpp
#include <cxxrelay/reflection.h>

class Document {
public:
    const std::string& getTitle() const {
        return title_;
    }

    void setTitle(const std::string& title) {
        title_ = title;
    }

    std::size_t getTitleLength() const {
        return title_.size();
    }

private:
    std::string title_;
};
```

Register its properties using `TypeBuilder::property()`:

```cpp
CxxRelay::TypeRegistry registry;

registry.type<Document>("Document")
    .property("title",
        &Document::getTitle,
        &Document::setTitle)
    .property("titleLength",
        &Document::getTitleLength);
```

The `title` property is readable and writable, while `titleLength` is read-only.

### Property Access

| Registration                | Read | Write |
|-----------------------------|:----:|:-----:|
| `.field()`                  |  ✓   |   ✓   |
| `.property(getter, setter)` |  ✓   |   ✓   |
| `.property(getter)`         |  ✓   |   —   |

Registered properties participate in the same serialization and reflection mechanisms as ordinary data fields.

### Serialization

```cpp
Document document;
document.setTitle("Project Report");

CxxRelay::Value value =
    registry.to_value(document);
```

The resulting representation contains both properties:

```json
{
  "title": "Project Report",
  "titleLength": 14
}
```

When deserializing, writable properties are restored through their setters. Read-only properties are ignored.

!!! tip "Working with legacy classes"
Property registration is particularly useful when integrating existing classes that expose data exclusively through
public accessor methods. No changes to the original class are required.

!!! note "Read-only properties"
A read-only property is included in serialization but is not restored during deserialization. Its value must be derived
from other state or initialized by the application.

For additional details, see [Reflection & Value](../reference/reflection-and-value.md).

[Continue to tool calling](tool-calling.md).
