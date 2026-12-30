// MYT-659 AC6: a reflective call holds the plan's cached target by
// reference. A nested invoke of the same Method on a receiver of another
// class re-resolves that target while the outer call is still running; each
// level still runs its own receiver's override.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";

class Base {
    public constructor() { }

    public function visit(int depth): string {
        return "B" + depth + Walker::next(depth);
    }
}

class Derived extends Base {
    public constructor() : super() { }

    public function visit(int depth): string {
        return "D" + depth + Walker::next(depth);
    }
}

class Walker {
    public static Method? visit = null;

    public static function next(int depth): string {
        if (depth == 0) {
            return "";
        }
        Object[] args = new Object[1];
        args[0] = new Int(depth - 1);
        Base receiver = new Base();
        if (depth % 2 == 0) {
            receiver = new Derived();
        }
        Method? m = Walker::visit;
        if (m == null) {
            return "?";
        }
        return " " + (string) m.invoke(receiver, args);
    }
}

Walker::visit = Class::forName("Base").getMethod("visit", 1);
Object[] start = new Object[1];
start[0] = new Int(5);
Method m = Class::forName("Base").getMethod("visit", 1);
print((string) m.invoke(new Base(), start));
print((string) m.invoke(new Derived(), start));
string all = "";
for (int i = 0; i < 300; i = i + 1) {
    all = (string) m.invoke(new Derived(), start);
}
print("hot: " + all);

// Expected output:
// B5 B4 D3 B2 D1 B0
// D5 B4 D3 B2 D1 B0
// hot: D5 B4 D3 B2 D1 B0
