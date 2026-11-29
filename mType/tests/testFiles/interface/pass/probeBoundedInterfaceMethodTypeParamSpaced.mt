// MYT-565 probe 6b (fixed by MYT-593): a bounded method type parameter on an
// INTERFACE method, written with a space before the closing `>`:
// `<K extends Comparable<K> >`. The lexer merges `>`, whitespace, `>` into a
// single `>>` token (Lexer::tryParseSpacedOperator), so this is the same token
// stream as probe 6's `>>`. Before MYT-593 both forms failed with "Expected '>'
// after generic type parameters", because the interface-method parser checked
// for a literal `>` instead of the `>>`-aware helper that class methods use.
// The unspaced form is probeBoundedInterfaceMethodTypeParamTarget.mt.

import * from "../../lib/interfaces/Comparable.mt";

interface Ranker {
    function <K extends Comparable<K> > better(K a, K b): K;
}

class SimpleRanker implements Ranker {
    public function <K extends Comparable<K> > better(K a, K b): K {
        if (a.compareTo(b) >= 0) {
            return a;
        }
        return b;
    }
}

class Score implements Comparable<Score> {
    private int p;
    public constructor(int p) { this.p = p; }
    public function getPoints(): int { return this.p; }
    public function compareTo(Score other): int { return this.p - other.getPoints(); }
}

Ranker r = new SimpleRanker();
Score best = r.better<Score>(new Score(9), new Score(4));
print(best.getPoints());

// Expected output:
// 9
