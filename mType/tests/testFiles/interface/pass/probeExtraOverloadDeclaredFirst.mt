// MYT-565 probe 4b (passing since MYT-581): the interface declares ONE `add`;
// the class declares an extra overload `add(int, T)` BEFORE the matching
// `add(T)`. Before MYT-581 only the class's first-declared overload was
// compared ("Method 'add' in class 'ArrPile' has 2 parameters but interface
// ..."); the implements-check now matches name plus arity.

import * from "../../lib/primitives/Int.mt";

interface Pile<T> {
    function add(T item): bool;
}

class ArrPile<T> implements Pile<T> {
    private int n;
    public function count(): int { return this.n; }
    public constructor() { this.n = 0; }
    public function add(int index, T item): bool { this.n = this.n + 1; return true; }
    public function add(T item): bool { this.n = this.n + 1; return true; }
}

Pile<Int> p = new ArrPile<Int>();
p.add(new Int(1));
p.add(new Int(2));
ArrPile<Int> q = new ArrPile<Int>();
q.add(0, new Int(5));
q.add(new Int(6));
print(q.count());

// Expected output:
// 2
