// MYT-565 probe 6c (WORKS, workaround): the interface declares the method type
// parameter WITHOUT a bound (`<K>`), and the implementing class keeps the bound
// (`<K extends Comparable<K>>`, which parses in a class). The implements-check
// does not compare method-level bounds, and bounds are not enforced at call
// sites anyway, so nothing is lost today.
// Design element: how to declare `sortedBy` / `minBy` / `maxBy` on the Stream
// interface until the probe 6 parser bug MYT-593 is fixed (MYT-576 / MYT-578).

import * from "../../lib/interfaces/Comparable.mt";

interface Ranker {
    function <K> better(K a, K b): K;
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
