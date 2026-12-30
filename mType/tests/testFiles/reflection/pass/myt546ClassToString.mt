// MYT-546: Class.toString() is getName(), so concatenation and print show
// the type's name now that member accessors return Class.
import * from "../../lib/reflect/Class.mt";

class Num { }
class Box<T> {
    public T? item;
}

Class closed = Class::forName("Box<Num>");
print("concat: " + closed);
print(Class::forName("Num[]"));
print("int: " + Class::forName("int") + ", void: " + Class::forName("void"));
print("field: " + Class::forName("Box").getDeclaredField("item").getType());
print("toString == getName: " + (closed.toString() == closed.getName()));

// Expected output:
// concat: Box<Num>
// Num[]
// int: int, void: void
// field: T
// toString == getName: true
