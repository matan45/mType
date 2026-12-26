// MYT-565 probe 5b, flipped by MYT-43: a class that does NOT implement
// Comparable is passed where `T extends Comparable<T>` is required. It used to
// compile and run, since the body does not call compareTo.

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
