// MYT-743: a frame names the place it was called from, for every kind of call
// and with or without arguments; the script itself comes last.
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Int.mt";

interface Fn { function apply(int a): int; }

function boom(string tag): int {
    if (tag.length() > 0) { throw new Exception(tag); }
    return 1;
}
function plain(): int { return boom("plain"); }
function plain(int a): int { return boom("plain int"); }
function <T> generic(T a, int b): int { return boom("generic"); }

class Kind {
    public int v;
    public constructor() { this.v = boom("constructor"); }
    public constructor(int v) {
        this.v = v;
        if (v == 7) { boom("constructor int"); }
    }
    public function one(): int { return boom("method"); }
    public static function none(): int { return boom("static"); }
    public static function lambda(): int {
        Fn f = a -> boom("lambda");
        return f.apply(1);
    }
    public function <U> typed(U u): int { return boom("generic method"); }
}
class Derived extends Kind {
    public constructor(): super(7) {}
}

class Calls {
    public static function run(int k): int {
        if (k == 0) { return plain(); }
        if (k == 1) { return plain(3); }
        if (k == 2) { return generic(new Int(1), 2); }
        if (k == 3) { return new Kind().v; }
        if (k == 4) { return new Derived().v; }
        if (k == 5) { return new Kind(1).one(); }
        if (k == 6) { return Kind::none(); }
        if (k == 7) { return Kind::lambda(); }
        if (k == 8) { return new Kind(1).typed<Int>(new Int(4)); }
        return 0;
    }
}

for (int k = 0; k < 9; k++) {
    try {
        Calls::run(k);
    } catch (Exception e) {
        print(e.getMessage());
        print(e.getStackTrace());
    }
}
print("done");
