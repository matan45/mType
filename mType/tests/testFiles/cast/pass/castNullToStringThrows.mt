// `string` holds no null, so the cast fails as it does for the other primitives.
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/Exception.mt";

function text(Object? value): string {
    return (string) value;
}

function attempt(Object? value): string {
    try {
        return text(value);
    } catch (Exception e) {
        return "failed: " + e.getMessage();
    }
}

string last = "";
for (int i = 0; i < 2000; i++) {
    last = attempt(new String("a"));
}
print(last);
print(attempt(null));
