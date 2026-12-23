// MYT-718: in a lambda of an instance method, a bare call is on that object,
// with or without lambda parameters and at any depth. The class's own methods
// were called on the lambda's first argument.
import * from "../../lib/primitives/Int.mt";

interface Mapper { function map(int k): int; }
interface Maker { function make(): int; }

class Base {
    protected int offset = 100;
    public constructor() {}
    public function shift(int k): int { return k + offset; }
}

class Shifter extends Base {
    public constructor() : super() {}
    public function own(int k): int { return k + offset + 1; }

    public function inherited(): int {
        Mapper m = k -> shift(k);
        Maker z = () -> shift(1);
        return m.map(2) + z.make();
    }

    public function ownMethod(): int {
        Mapper m = k -> own(k);
        Maker z = () -> own(1);
        return m.map(2) + z.make();
    }

    public function nested(): int {
        Mapper outer = k -> {
            Mapper inner = j -> { return shift(j) + own(j); };
            return inner.map(k) + shift(k);
        };
        return outer.map(3);
    }
}

Shifter s = new Shifter();
print(s.inherited());
print(s.ownMethod());
print(s.nested());
