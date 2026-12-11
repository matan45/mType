// MYT-565 probe 5b (LIMIT, tripwire, MYT-43): a class that does NOT implement
// Comparable is passed where `T extends Comparable<T>` is required. The bound
// is parsed but never checked, so this compiles and runs. The body does not
// call compareTo, so nothing fails at run time either.
// Design element: MYT-576 natural ordering must land before MYT-43 tightens
// bound enforcement.
// Tripwire: flips to a compile error when MYT-43 enforces bounds.

import * from "../../lib/interfaces/Comparable.mt";

class Plain {
    private int id;
    public constructor(int id) { this.id = id; }
    public function getId(): int { return this.id; }
}

function <T extends Comparable<T>> firstOf(T a, T b): T {
    return a;
}

Plain p = firstOf<Plain>(new Plain(1), new Plain(2));
print(p.getId());

// Expected output:
// 1
