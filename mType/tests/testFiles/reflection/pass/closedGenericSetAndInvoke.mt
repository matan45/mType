// MYT-558: invoke and Field.set through a closed view check the substituted
// types: Box<Int>.set takes an Int (a raw int passes, as a compiled call
// passes it) and rejects a string; a T? field takes null, a T field does not.
// Through the open Box the check is the erasure (Object), as before.
import * from "../../lib/primitives/String.mt";
import * from "../../lib/reflect/Array.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";

class Box<T> {
    public T value;
    public T? spare;

    public constructor(T value) {
        this.value = value;
        this.spare = null;
    }

    public function set(T value): void {
        this.value = value;
    }
}

Box<Int> box = new Box<Int>(new Int(1));
Class closed = Class::forName("Box<Int>");
Method set = closed.getMethod("set", 1);
Object[] args = new Object[1];
int[] raw = [5];
args[0] = Array::get(raw, 0);
set.invoke(box, args);
print("raw int: " + box.value.getValue());
args[0] = new Int(6);
set.invoke(box, args);
print("Int: " + box.value.getValue());
args[0] = new String("seven");
try {
    set.invoke(box, args);
} catch (IllegalArgumentException e) {
    print("invoke rejected: " + e.getMessage());
}
closed.getField("value").set(box, new Int(8));
print("set Int: " + box.value.getValue());
try {
    closed.getField("value").set(box, args[0]);
} catch (IllegalArgumentException e) {
    print("set rejected: " + e.getMessage());
}
closed.getField("spare").set(box, null);
print("spare null: " + (box.spare == null));
try {
    closed.getField("value").set(box, null);
} catch (IllegalArgumentException e) {
    print("null rejected: " + e.getMessage());
}
args[0] = new Int(9);
Class::forName("Box").getMethod("set", 1).invoke(box, args);
print("open view: " + box.value.getValue());

// Expected output:
// raw int: 5
// Int: 6
// invoke rejected: Argument 1 of Box<Int>.set(Int): expected Int, got String
// set Int: 8
// set rejected: Cannot set field Box<Int>.value of type Int to String
// spare null: true
// null rejected: Cannot set field Box<Int>.value of type Int to null
// open view: 9
