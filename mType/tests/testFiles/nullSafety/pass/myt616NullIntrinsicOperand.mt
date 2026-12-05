// MYT-616: a null receiver or argument of a primitive-box intrinsic
// (Int/Float/Bool/String getValue, add, equals, and, length, concat, ...) is a
// NullPointerException naming the call, at the call's own line, in both tiers.
// It was "Cannot unbox Int: unexpected value type" at <unknown>:1:1; under the
// JIT the Bool and String intrinsics read the null as false / an empty string
// and carried on.
// The nulls here are unset elements of object arrays. Each probe runs its
// call 1500 times on a real box (enough to compile the loop) and then once on
// the null element.

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/NullPointerException.mt";

function intGetValue(Int[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { acc = acc + xs[i / 1500].getValue(); }
    return acc;
}

function intAddNullArgument(Int[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { acc = acc + xs[0].add(xs[i / 1500]).getValue(); }
    return acc;
}

function intAddNullReceiver(Int[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { acc = acc + xs[i / 1500].add(xs[0]).getValue(); }
    return acc;
}

function intEquals(Int[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { if (xs[0].equals(xs[i / 1500])) { acc = acc + 1; } }
    return acc;
}

function floatGetValue(Float[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { if (xs[i / 1500].getValue() > 1.0) { acc = acc + 1; } }
    return acc;
}

function boolGetValue(Bool[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { if (xs[i / 1500].getValue()) { acc = acc + 1; } }
    return acc;
}

function boolAnd(Bool[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { if (xs[0].and(xs[i / 1500]).getValue()) { acc = acc + 1; } }
    return acc;
}

function boolNot(Bool[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { if (xs[i / 1500].not().getValue()) { acc = acc + 1; } }
    return acc;
}

function stringLength(String[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { acc = acc + xs[i / 1500].length(); }
    return acc;
}

function stringEquals(String[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { if (xs[0].equals(xs[i / 1500])) { acc = acc + 1; } }
    return acc;
}

function stringConcat(String[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { acc = acc + xs[i / 1500].concat(xs[0]).length(); }
    return acc;
}

Int[] ints = new Int[2];
ints[0] = new Int(3);
Float[] floats = new Float[2];
floats[0] = new Float(1.5);
Bool[] bools = new Bool[2];
bools[0] = new Bool(true);
String[] strings = new String[2];
strings[0] = new String("ab");

try { print(intGetValue(ints)); } catch (NullPointerException e) { print("Int.getValue: " + e.getMessage()); }
try { print(intAddNullArgument(ints)); } catch (NullPointerException e) { print("Int.add: " + e.getMessage()); }
try { print(intAddNullReceiver(ints)); } catch (NullPointerException e) { print("Int.add: " + e.getMessage()); }
try { print(intEquals(ints)); } catch (NullPointerException e) { print("Int.equals: " + e.getMessage()); }
try { print(floatGetValue(floats)); } catch (NullPointerException e) { print("Float.getValue: " + e.getMessage()); }
try { print(boolGetValue(bools)); } catch (NullPointerException e) { print("Bool.getValue: " + e.getMessage()); }
try { print(boolAnd(bools)); } catch (NullPointerException e) { print("Bool.and: " + e.getMessage()); }
try { print(boolNot(bools)); } catch (NullPointerException e) { print("Bool.not: " + e.getMessage()); }
try { print(stringLength(strings)); } catch (NullPointerException e) { print("String.length: " + e.getMessage()); }
try { print(stringEquals(strings)); } catch (NullPointerException e) { print("String.equals: " + e.getMessage()); }
try { print(stringConcat(strings)); } catch (NullPointerException e) { print("String.concat: " + e.getMessage()); }

// Expected output:
// Int.getValue: Cannot call method 'getValue' on null object
// Int.add: Cannot call method 'add' with a null argument
// Int.add: Cannot call method 'add' on null object
// Int.equals: Cannot call method 'equals' with a null argument
// Float.getValue: Cannot call method 'getValue' on null object
// Bool.getValue: Cannot call method 'getValue' on null object
// Bool.and: Cannot call method 'and' with a null argument
// Bool.not: Cannot call method 'not' on null object
// String.length: Cannot call method 'length' on null object
// String.equals: Cannot call method 'equals' with a null argument
// String.concat: Cannot call method 'concat' on null object
