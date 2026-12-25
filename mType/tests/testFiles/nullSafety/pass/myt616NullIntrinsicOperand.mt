// MYT-616: a null receiver or argument of a primitive-box intrinsic
// (Int/Float/Bool/String getValue, add, equals, and, length, concat, ...) is a
// NullPointerException naming the call, at the call's own line, in both tiers.
// It was "Cannot unbox Int: unexpected value type" at <unknown>:1:1; under the
// JIT the Bool and String intrinsics read the null as false / an empty string
// and carried on.
// The nulls here are fields that nothing has set. Each probe runs its call
// 1500 times on a real box (enough to compile the loop) and then once on the
// null one.

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/NullPointerException.mt";

class IntSlot { public Int box; }
class FloatSlot { public Float box; }
class BoolSlot { public Bool box; }
class StringSlot { public String box; }

function intGetValue(IntSlot[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { acc = acc + xs[i / 1500].box.getValue(); }
    return acc;
}

function intAddNullArgument(IntSlot[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { acc = acc + xs[0].box.add(xs[i / 1500].box).getValue(); }
    return acc;
}

function intAddNullReceiver(IntSlot[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { acc = acc + xs[i / 1500].box.add(xs[0].box).getValue(); }
    return acc;
}

function intEquals(IntSlot[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { if (xs[0].box.equals(xs[i / 1500].box)) { acc = acc + 1; } }
    return acc;
}

function floatGetValue(FloatSlot[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { if (xs[i / 1500].box.getValue() > 1.0) { acc = acc + 1; } }
    return acc;
}

function boolGetValue(BoolSlot[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { if (xs[i / 1500].box.getValue()) { acc = acc + 1; } }
    return acc;
}

function boolAnd(BoolSlot[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { if (xs[0].box.and(xs[i / 1500].box).getValue()) { acc = acc + 1; } }
    return acc;
}

function boolNot(BoolSlot[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { if (xs[i / 1500].box.not().getValue()) { acc = acc + 1; } }
    return acc;
}

function stringLength(StringSlot[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { acc = acc + xs[i / 1500].box.length(); }
    return acc;
}

function stringEquals(StringSlot[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { if (xs[0].box.equals(xs[i / 1500].box)) { acc = acc + 1; } }
    return acc;
}

function stringConcat(StringSlot[] xs): int {
    int acc = 0;
    for (int i = 0; i <= 1500; i++) { acc = acc + xs[i / 1500].box.concat(xs[0].box).length(); }
    return acc;
}

IntSlot[] ints = [new IntSlot(), new IntSlot()];
ints[0].box = new Int(3);
FloatSlot[] floats = [new FloatSlot(), new FloatSlot()];
floats[0].box = new Float(1.5);
BoolSlot[] bools = [new BoolSlot(), new BoolSlot()];
bools[0].box = new Bool(true);
StringSlot[] strings = [new StringSlot(), new StringSlot()];
strings[0].box = new String("ab");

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
