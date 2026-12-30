// Value patterns compare as `==` does, like the labels of a switch.

import { Int } from "../../lib/primitives/Int.mt";
import { Float } from "../../lib/primitives/Float.mt";
import { Bool } from "../../lib/primitives/Bool.mt";
import { String } from "../../lib/primitives/String.mt";

function onInt(Int? value): string {
    match (value) {
        case 1 -> { return "one"; }
        case 2.0 -> { return "two"; }
        case null -> { return "null"; }
        case Int i -> { return "Int " + i; }
        default -> { return "other"; }
    }
    return "none";
}

function onBool(Bool value): string {
    match (value) {
        case true -> { return "yes"; }
        case false -> { return "no"; }
    }
    return "neither";
}

function onFloat(Float value): string {
    match (value) {
        case 2 -> { return "two"; }
        case 2.5 -> { return "two and a half"; }
        default -> { return "other"; }
    }
    return "none";
}

function onString(String? value, string wanted): string {
    match (value) {
        case "a" -> { return "a"; }
        case wanted -> { return "wanted"; }
        default -> { return "other"; }
    }
    return "none";
}

function onPrimitive(int value, Int boxed): string {
    match (value) {
        case boxed -> { return "boxed"; }
        case 2 -> { return "two"; }
        default -> { return "other"; }
    }
    return "none";
}

print("Int?: " + onInt(new Int(1)) + ", " + onInt(new Int(2)) + ", " + onInt(null) + ", " + onInt(new Int(9)));
print("Bool: " + onBool(new Bool(true)) + ", " + onBool(new Bool(false)));
print("Float: " + onFloat(new Float(2.0)) + ", " + onFloat(new Float(2.5)) + ", " + onFloat(new Float(3.0)));
print("String?: " + onString(new String("a"), "b") + ", " + onString(new String("b"), "b") + ", " + onString(null, "b"));
print("int: " + onPrimitive(1, new Int(1)) + ", " + onPrimitive(2, new Int(1)) + ", " + onPrimitive(3, new Int(1)));

// No value pattern fits and there is no default.
match (new Int(5)) {
    case 1 -> { print("wrong"); }
}
print("done");
