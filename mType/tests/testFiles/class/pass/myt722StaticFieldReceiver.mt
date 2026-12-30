// MYT-722: a method call on a primitive static field boxes it like a local.
// It failed with "Class not found: string".
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";

class Holder {
    public static string shared = "abc";
    public static int count = 7;
    public static float ratio = 1.5;
    public static bool flag = true;
}

class Heir extends Holder {
}

interface Reader { function read(int n): string; }

function fromFunction(): int {
    return Holder::shared.length();
}

class Caller {
    public function fromMethod(): string {
        return Holder::shared.toUpperCase() + Holder::count.toString();
    }
    public static function fromStatic(): int {
        return Holder::shared.length() + Holder::count;
    }
}

print(Holder::shared.length());
print(Holder::shared.toUpperCase());
print(Holder::count.toString() + "!");
print(Holder::ratio.toString());
print(Holder::flag.toString());
print(Heir::shared.length());
print(fromFunction());
print(new Caller().fromMethod());
print(Caller::fromStatic());
Reader r = n -> Holder::shared.toUpperCase().getValue();
print(r.read(1));
print(Holder::shared.toUpperCase().length());
