// A switch compares its value with the labels as `==` does: a box matches the
// primitive it holds, an int matches the same float.

import { Int } from "../../lib/primitives/Int.mt";
import { Float } from "../../lib/primitives/Float.mt";
import { Bool } from "../../lib/primitives/Bool.mt";
import { String } from "../../lib/primitives/String.mt";

function onInt(Int value): string {
    switch (value) {
        case 1: return "one";
        case 2: return "two";
        default: return "other";
    }
}

function onMaybeInt(Int? value): string {
    switch (value) {
        case 1: return "one";
        case 2: return "two";
        default: return "other";
    }
}

function withNull(Int? value): string {
    switch (value) {
        case null: return "null";
        case 2: return "two";
        default: return "other";
    }
}

function onBool(Bool value): string {
    switch (value) {
        case true: return "yes";
        case false: return "no";
    }
    return "neither";
}

function onFloat(Float value): string {
    switch (value) {
        case 1.5: return "one and a half";
        case 2: return "two";
        default: return "other";
    }
}

function onString(String? value, string wanted): string {
    switch (value) {
        case wanted: return "wanted";
        case "b": return "b";
        default: return "other";
    }
}

function onStringLiterals(String? value): string {
    switch (value) {
        case "a": return "a";
        case "b": return "b";
        default: return "other";
    }
}

function boxedLabel(int value, Int one, Int? two): string {
    switch (value) {
        case one: return "one";
        case two: return "two";
        case 3: return "three";
        default: return "other";
    }
}

function mixedLabels(Int value, Int boxed, int plain): string {
    switch (value) {
        case boxed: return "boxed";
        case plain: return "plain";
        case 7.0: return "seven";
        default: return "other";
    }
}

print("Int: " + onInt(new Int(1)) + " " + onInt(new Int(2)) + " " + onInt(new Int(3)) + " " + onInt(2));
print("Int?: " + onMaybeInt(new Int(2)) + " " + onMaybeInt(null));
print("case null: " + withNull(null) + " " + withNull(new Int(2)) + " " + withNull(new Int(5)));
print("Bool: " + onBool(new Bool(true)) + " " + onBool(new Bool(false)));
print("Float: " + onFloat(new Float(1.5)) + " " + onFloat(new Float(2.0)) + " " + onFloat(new Float(2.5)));
print("String: " + onString(new String("a"), "a") + " " + onString(new String("b"), "a") + " " + onString(null, "a"));
print("String literals: " + onStringLiterals(new String("a")) + " " + onStringLiterals(new String("b")) + " "
    + onStringLiterals(null));
print("boxed label: " + boxedLabel(1, new Int(1), new Int(2)) + " " + boxedLabel(2, new Int(1), new Int(2)) + " "
    + boxedLabel(3, new Int(1), null) + " " + boxedLabel(2, new Int(1), null));
print("mixed labels: " + mixedLabels(new Int(4), new Int(4), 5) + " " + mixedLabels(new Int(5), new Int(4), 5) + " "
    + mixedLabels(new Int(7), new Int(4), 5) + " " + mixedLabels(new Int(8), new Int(4), 5));

// Primitives: int and float.
switch (2.0) {
    case 2: print("2.0 is 2"); break;
    default: print("2.0 is not 2");
}
int two = 2;
switch (two) {
    case 1.5: print("2 is 1.5"); break;
    case 2.0: print("2 is 2.0"); break;
    default: print("2 is nothing");
}
Float boxedTwo = new Float(2.0);
switch (two) {
    case boxedTwo: print("2 is Float 2.0"); break;
    default: print("2 is not Float 2.0");
}

// The value and the labels are evaluated once, the labels in order.
string trace = "";
function subject(): Int { trace += "subject "; return new Int(3); }
function label(int value): int { trace += "label" + value + " "; return value; }
switch (subject()) {
    case label(1): print("1"); break;
    case label(3): print("3"); break;
    case label(4): print("4"); break;
}
print(trace);

// Fall through and nested switches.
Int outer = new Int(1);
Int inner = new Int(2);
string path = "";
switch (outer) {
    case 1:
        switch (inner) {
            case 1: path += "wrong"; break;
            case 2: path += "inner "; break;
        }
        path += "outer ";
    case 2:
        path += "through";
        break;
    default:
        path += "wrong";
}
print(path);

// In a lambda, with a captured box.
interface Namer { function name(): string; }
Namer namer = () -> {
    switch (outer) {
        case 1: return "lambda one";
        default: break;
    }
    return "lambda other";
};
print(namer.name());

// An element and a field.
class Holder { public Int? n = new Int(2); }
Int[] values = [new Int(1), new Int(2)];
Holder holder = new Holder();
switch (values[1]) { case 2: print("element"); break; default: print("wrong"); }
switch (holder.n) { case 2: print("field"); break; default: print("wrong"); }
holder.n = null;
switch (holder.n) { case 2: print("wrong"); break; default: print("null field"); }
