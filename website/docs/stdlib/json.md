---
title: JSON
sidebar_position: 9
---

# JSON

`lib/json/Json.mt` provides type-driven JSON serialization and deserialization. Unlike key-value JSON libraries, mType's `Json` works directly against your classes — you serialize an object and deserialize back into a typed instance.

`Json` is a static facade — every method is called with `Json::method(...)`.

## Serialize

```mtype
import * from "lib/json/Json.mt";

class User {
    public string name;
    public int    age;
    public constructor(string name, int age) {
        this.name = name;
        this.age = age;
    }
}

User u = new User("Alice", 30);
string raw = Json::serialize(u);
print(raw);
// {
//     "__type": "User",
//     "age": 30,
//     "name": "Alice"
// }
```

For pretty-printed output:

```mtype
string pretty  = Json::stringify(u);  // multi-line, indented
string compact = Json::compact(u);    // single-line
string fmtted  = Json::format(raw);   // re-format an existing string
```

To control whether static fields appear and to choose pretty/compact in one call:

```mtype
string out = Json::serializeWithOptions(u, /*includeStatic=*/false, /*prettyPrint=*/true);
```

## Deserialize

The deserializer needs to know which class to construct. Pass the class name as a string:

```mtype
string raw = "{\"name\":\"Alice\",\"age\":30}";
User u = Json::deserializeAs(raw, "User");
print(u.name);   // Alice
print(u.age);    // 30
```

A text that names the class itself, as `Json::serialize` writes it (`"__type": "User"`), needs no class name:

```mtype
User u = Json::deserialize<User>(Json::serialize(user));
```

### What deserializing sets

No constructor and no field initializer runs. Every instance field the class declares or inherits is set from the JSON:

| JSON | Field |
|---|---|
| a value of the field's type | that value; an array's elements are converted with the element type, so `Item[]` needs no `__type` per element. The array is of the declared type: `int[]`, `Item[]` |
| nested arrays for `int[][]` and deeper | an array of arrays; the rows may differ in length. Serializing writes the same form |
| a whole number for an `int` | `3`, also written `3.0`; `3.7` and a number outside the range of an int are an error |
| an object for a generic class, `Box<Item>` | the declared type arguments are used, so no `__generics` is needed |
| an object with a `__type` | an object of that class, which must be the declared class, a subclass or an implementation of the declared interface |
| a plain number, boolean or string for an `Int`, `Float`, `Bool` or `String` field | boxed |
| `null` | `null` for a class or array field; an error for `int`, `float`, `bool` and `string`, also inside an array of them |
| the key is missing | the type's default: `0`, `0.0`, `false`, `""` or `null` (not the field's initializer) |
| a key the class does not declare | ignored |
| anything else | an error that names the field |

Use a box type for an optional value:

```mtype
class Settings {
    public Int?    limit;   // 5, null or left out
    public String? name;
    public constructor() { }
}

Settings s = Json::deserializeAs("{\"limit\": 5, \"name\": null}", "Settings");
```

A field name declared both in a class and in its superclass is one JSON key. It sets the field of the class nearest to the object's own; the other one gets its default.

Static fields are set only from `__static`, which `serializeWithOptions` writes, and a `static final` field keeps its value. An abstract class cannot be deserialized.

### Errors

A text that is not JSON, a value that does not fit, an unknown class, an object that refers back to itself (when serializing) and a file that cannot be read or written are a `RuntimeException` from `lib/exceptions`. Its message says what is wrong and where:

```mtype
import * from "lib/exceptions/RuntimeException.mt";

try {
    User u = Json::deserializeAs("{\"name\": \"Alice\", \"age\": \"x\"}", "User");
    print(u.name);
} catch (RuntimeException e) {
    print(e.getMessage());
    // JSON deserialization type mismatch for field 'age': expected int, got string
}
```

Arrays and objects may be nested 1000 levels deep in a text.

In a string, `\uXXXX` is the character with that code, as UTF-8. A character above `\uFFFF` is written as a surrogate pair, `\uD83D\uDE00` for 😀; one half of a pair without the other is an error.

## File I/O

```mtype
// Read JSON from disk and deserialize as User.
User u = Json::readFromFile("/path/to/user.json", "User");

// Serialize and write to disk.
Json::writeToFile("/path/to/out.json", u);

// Pretty-print and include static fields.
Json::writeToFileWithOptions("/path/out-pretty.json", u, /*includeStatic=*/true, /*pretty=*/true);
```

## API Summary

| Method | Returns |
|---|---|
| `Json::serialize<T>(T obj)` | `string` (compact) |
| `Json::serializeWithOptions<T>(T obj, bool includeStatic, bool prettyPrint)` | `string` |
| `Json::stringify<T>(T obj)` | `string` (pretty) |
| `Json::compact<T>(T obj)` | `string` (single-line) |
| `Json::deserialize<T>(string json)` | `T` (uses inferred type) |
| `Json::deserializeAs<T>(string json, string className)` | `T` |
| `Json::format(string json)` | `string` (re-formatted) |
| `Json::readFromFile<T>(string path, string className)` | `T` |
| `Json::writeToFile<T>(string path, T obj)` | `void` |
| `Json::writeToFileWithOptions<T>(string path, T obj, bool includeStatic, bool prettyPrint)` | `void` |

## See Also

- [Networking / JsonApi](net.md#json-over-http--jsonapi-instance-class) — JSON-over-HTTP convenience wrapper.
- [Reflection](reflect.md) — `Json` finds a class's fields with the same lookup as `Class`, but reads and writes every instance field the class declares or inherits, whatever its access modifier. Deserializing does not run a constructor, and annotations are ignored.
