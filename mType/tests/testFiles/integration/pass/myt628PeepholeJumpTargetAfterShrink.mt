// MYT-628: the peephole optimizer analyzes jump targets once per pass. After
// a rewrite that made the program shorter, every later offset it had gathered
// was off by the rewrite's delta, so `PUSH_NULL; POP` was removed although a
// jump lands on that POP: the join of a safe call `x?.m()`. The non-null path
// then kept the call's result on the stack; with the write-back of MYT-631
// right behind it, that result (null) was stored into the variable.
value class Counter {
    public int n;
    public constructor(int n) { this.n = n; }
    public function bump(): void { this.n = this.n + 1; }
    public function get(): int { return this.n; }
}

class Node {
    public int hits;
    public constructor() { this.hits = 0; }
    public function hit(): void { this.hits = this.hits + 1; }
}

// The array store and the element call are shortened by earlier rewrites.
Counter[] xs = new Counter[1];
xs[0] = new Counter(1);
xs[0].bump();

Counter? maybe = new Counter(3);
maybe?.bump();
print("value: " + maybe?.get());

Node? node = new Node();
int before = 7;
node?.hit();
node?.hit();
print("reference: " + node?.hits + " " + before);

// Expected output:
// value: 4
// reference: 2 7
