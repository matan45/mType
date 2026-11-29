// MYT-593 guard: after an interface method whose type parameter list ends in
// a `>>` token (`<K extends Comparable<K>>`), the rest of the interface and the
// program must still parse normally. The parser splits that `>>` into two `>`
// with a pending-`>` flag. If the flag were left set, a later nested generic
// such as `Box<Box<Int>>` or a generic call `t.better<Score>(...)` would close
// one level too early.

import * from "../../lib/interfaces/Comparable.mt";
import * from "../../lib/primitives/Box.mt";
import * from "../../lib/primitives/Int.mt";

interface Tools {
    function <K extends Comparable<K>> better(K a, K b): K;
    function wrap(int v): Box<Box<Int>>;
}

class ToolsImpl implements Tools {
    public function <K extends Comparable<K>> better(K a, K b): K {
        if (a.compareTo(b) >= 0) {
            return a;
        }
        return b;
    }
    public function wrap(int v): Box<Box<Int>> {
        return new Box<Box<Int>>(new Box<Int>(new Int(v)));
    }
}

class Score implements Comparable<Score> {
    private int p;
    public constructor(int p) { this.p = p; }
    public function getPoints(): int { return this.p; }
    public function compareTo(Score other): int { return this.p - other.getPoints(); }
}

Tools t = new ToolsImpl();
Box<Box<Int>> bb = t.wrap(6);
Box<Int> inner = bb.getValue();
Int i = inner.getValue();
print(i.getValue());
Score s = t.better<Score>(new Score(1), new Score(3));
print(s.getPoints());

// Expected output:
// 6
// 3
