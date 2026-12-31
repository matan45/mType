// What the built-in functions take: an int where a float is needed, and a box
// where its value is.

import * from "../../lib/exceptions/RuntimeException.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

String text = new String("abcdef");
Int two = new Int(2);
print(strLength(text));
print(substring(text, two, new Int(3)));
print(indexOf(text, "c"));
print(compareStrings(text, text));
print(toUpperCase("" + two + text));

print(sqrt(4));
print(sqrt(new Float(6.25)));
print(atan2(0, 1));

String? maybe = strLength("x") == 1 ? text : null;
if (maybe != null) {
    print(strLength(maybe));
}

await delay(new Int(1));
try {
    await delayReject(two, new RuntimeException("rejected"));
} catch (RuntimeException e) {
    print(e.getMessage());
}
