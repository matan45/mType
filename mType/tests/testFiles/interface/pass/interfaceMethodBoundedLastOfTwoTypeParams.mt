// MYT-593: an interface method whose LAST type parameter has a generic bound,
// after an unbounded one: `<V, K extends Comparable<K>>`. The bound's `>` and
// the list's `>` lex as one `>>` token. Before MYT-593 the interface-method
// parser rejected this with "Expected '>' after generic type parameters".

import * from "../../lib/interfaces/Comparable.mt";
import * from "../../lib/primitives/Int.mt";

interface Picker {
    function <V, K extends Comparable<K>> labelOfLarger(V first, V second, K a, K b): V;
}

class MaxPicker implements Picker {
    public function <V, K extends Comparable<K>> labelOfLarger(V first, V second, K a, K b): V {
        if (a.compareTo(b) >= 0) {
            return first;
        }
        return second;
    }
}

class Score implements Comparable<Score> {
    private int p;
    public constructor(int p) { this.p = p; }
    public function getPoints(): int { return this.p; }
    public function compareTo(Score other): int { return this.p - other.getPoints(); }
}

Picker p = new MaxPicker();
Int label = p.labelOfLarger<Int, Score>(new Int(10), new Int(20), new Score(2), new Score(5));
print(label.getValue());
Int other = p.labelOfLarger<Int, Score>(new Int(10), new Int(20), new Score(8), new Score(5));
print(other.getValue());

// Expected output:
// 20
// 10
