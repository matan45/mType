// MYT-565 probe 6 TARGET (fixed by MYT-593): a bounded method type parameter
// on an interface method written without a space: `<K extends Comparable<K>>`.
// The bound's closing `>` and the list's closing `>` lex as one `>>` token.
// Before MYT-593 the interface-method parser checked for a literal `>` and
// failed with "Expected '>' after generic type parameters"; it now uses the
// same `>>`-aware closer as class methods. The spaced form `<K ... <K> >` is
// probeBoundedInterfaceMethodTypeParamSpaced.mt.

import * from "../../lib/interfaces/Comparable.mt";

interface Ranker {
    function <K extends Comparable<K>> better(K a, K b): K;
}

class SimpleRanker implements Ranker {
    public function <K extends Comparable<K>> better(K a, K b): K {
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
Score best = r.better<Score>(new Score(3), new Score(7));
print(best.getPoints());

// Expected output:
// 7
