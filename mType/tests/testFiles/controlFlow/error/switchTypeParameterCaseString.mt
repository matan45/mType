// A T may be anything: it cannot be compared with a string.
import { String } from "../../lib/primitives/String.mt";

function <T> name(T value): string {
    switch (value) {
        case "a": return "a";
        default: return "other";
    }
}
print(name(new String("a")));
