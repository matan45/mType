// MYT-720: the box type is the nullable form of a primitive.
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Int.mt";

function describe(String? s): string {
    if (s == null) {
        return "none";
    }
    string text = s;
    return text;
}

String? name = null;
Int? count = null;
print(name == null);
print(count == null);
print(describe(null));
print(describe(new String("some")));
bool c = false;
String? picked = c ? new String("x") : null;
print(picked == null);
