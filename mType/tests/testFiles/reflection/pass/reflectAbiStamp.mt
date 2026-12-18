// MYT-555: lib/reflect carries the reflection ABI it is written against and
// checks it against the engine's before main (Class's static initializer);
// Class::requireAbi is that check.
import * from "../../lib/reflect/Class.mt";

print("REFLECT_ABI: " + Class::REFLECT_ABI);
print("matches: " + Class::requireAbi(Class::REFLECT_ABI, 1));
try {
    int _never = Class::requireAbi(1, 2);
    print("FAIL: mismatch accepted");
} catch (IllegalStateException e) {
    print("mismatch: " + e.getMessage());
}

// Expected output:
// REFLECT_ABI: 1
// matches: 1
// mismatch: lib/reflect expects reflection ABI 1, engine provides 2; use the mTypeLib release that matches this mType
