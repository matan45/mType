// MYT-722: an unknown method on a primitive static field.
import * from "../../lib/primitives/String.mt";

class Holder {
    public static string shared = "abc";
}

print(Holder::shared.nope());
