import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/Exception.mt";

// A cast of null to a box class gives null, as for any other class. It used
// to fail with "Cannot cast null to Int", or to give the text "null".
class Pet {}

function <T> as(Object? o): T? {
    return (T) o;
}

function countNulls(int rounds): int {
    Object? nothing = null;
    int nulls = 0;
    for (int i = 0; i < rounds; i++) {
        Int? n = (Int) nothing;
        Float? f = (Float) nothing;
        Bool? b = (Bool) nothing;
        String? s = (String) nothing;
        if (n == null && f == null) { nulls = nulls + 1; }
        if (b == null && s == null) { nulls = nulls + 1; }
    }
    return nulls;
}

String? text = null;
String? copy = (String) text;
print(copy == null);
print(((Int) null) == null);
print(((Float) null) == null);
print(((Bool) null) == null);
print(((String) null) == null);
print(((Pet) null) == null);
print(as<Int>(null) == null);
print(as<String>(null) == null);
print(countNulls(5000));

// A value still casts.
Object three = new Int(3);
print(((Int) three).getValue());
try {
    Object? nothing = null;
    int n = (int) nothing;
    print(n);
} catch (Exception e) {
    print(e.getMessage());
}
