// MYT-613 (item 5): bootstrap of "MYT-613 a cached box has the class of its
// own interpreter" (LibraryTestSuite_ProcessState.cpp). Declarations only.
// Each function returns a key read back from a store-backed set: the native
// store hands out boxes from the process-wide box caches (Int -128..256,
// Bool, a few common Float values, interned String contents).
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/String.mt";

function intKey(): Int {
    HashSet<Int> keys = new HashSet<Int>();
    keys.add(new Int(5));
    for (Int key : keys) { return key; }
    return new Int(-1);
}

function boolKey(): Bool {
    HashSet<Bool> keys = new HashSet<Bool>();
    keys.add(new Bool(true));
    for (Bool key : keys) { return key; }
    return new Bool(false);
}

function floatKey(): Float {
    HashSet<Float> keys = new HashSet<Float>();
    keys.add(new Float(1.0));
    for (Float key : keys) { return key; }
    return new Float(-1.0);
}

function stringKey(): String {
    HashSet<String> keys = new HashSet<String>();
    keys.add(new String("cached"));
    for (String key : keys) { return key; }
    return new String("none");
}

function emptyStringKey(): String {
    HashSet<String> keys = new HashSet<String>();
    keys.add(new String(""));
    for (String key : keys) { return key; }
    return new String("none");
}
