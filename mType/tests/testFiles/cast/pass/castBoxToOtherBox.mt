// A box class is a class like any other: an object is cast to it only when it
// is one. `(String) o` made a string of any object, and the others had a
// message of their own.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/ClassCastException.mt";

class Dog {
    public constructor() { }
    @Override
    public function toString(): string { return "a dog"; }
}

function toInt(Object? o): string {
    try { Int? value = (Int) o; return value == null ? "null" : "Int " + value.getValue(); }
    catch (ClassCastException e) { return e.getMessage(); }
}
function toFloat(Object? o): string {
    try { Float? value = (Float) o; return value == null ? "null" : "Float " + value.getValue(); }
    catch (ClassCastException e) { return e.getMessage(); }
}
function toBool(Object? o): string {
    try { Bool? value = (Bool) o; return value == null ? "null" : "Bool " + value.getValue(); }
    catch (ClassCastException e) { return e.getMessage(); }
}
function toText(Object? o): string {
    try { String? value = (String) o; return value == null ? "null" : "String " + value.getValue(); }
    catch (ClassCastException e) { return e.getMessage(); }
}
// Through a type parameter.
function <T> cast(Object o): string {
    try { T value = (T) o; return value.toString(); }
    catch (ClassCastException e) { return e.getMessage(); }
}
// To the primitives.
function toPlainText(Object o): string {
    try { return "string " + (string) o; }
    catch (ClassCastException e) { return e.getMessage(); }
}
function toPlainInt(Object o): string {
    try { int value = (int) o; return "int " + value; }
    catch (ClassCastException e) { return e.getMessage(); }
}

function boxes(Object? o): string {
    return toInt(o) + " | " + toFloat(o) + " | " + toBool(o) + " | " + toText(o);
}
function open(Object o): string {
    return cast<Int>(o) + " | " + cast<String>(o) + " | " + cast<Dog>(o);
}
function plain(Object o): string {
    return toPlainInt(o) + " | " + toPlainText(o);
}

Object[] values = [new Int(1), new Float(2.5), new Bool(true), new String("text"), new Dog()];
string[] first = new string[5];
for (int i = 0; i < 5; i++) {
    first[i] = boxes(values[i]) + "\n" + open(values[i]) + "\n" + plain(values[i]);
    print(first[i]);
}
print(boxes(null));

// The same in compiled code.
int same = 0;
for (int i = 0; i < 3000; i++) {
    Object value = values[i % 5];
    string now = boxes(value) + "\n" + open(value) + "\n" + plain(value);
    if (now == first[i % 5]) { same++; }
}
print(same);
