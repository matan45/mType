import * from "../../lib/primitives/Int.mt";
// A statement leaves nothing on the operand stack: `match`, `await p;`,
// `new X();`, and expressions whose value nobody reads. In a loop every pass
// used to leave one value more. The test runner checks that the JIT finds the
// same stack on every way to the loop head.
class Base { public int hits = 0; public function hit(): int { this.hits = this.hits + 1; return this.hits; } }
class Node extends Base {
    public int n;
    public constructor(int n) : super() { this.n = n; }
    public function hit(): int { super.hit(); return this.n; }
}
function async one(): Promise<Int> { return new Int(1); }

function matches(int p, Node nd, Node? maybe): int {
    int acc = 0;
    for (int i = 0; i < 3; i++) {
        match ((p + i) % 3) { case 0 -> { acc = acc + 1; } case 1 -> { nd.hit(); } default -> { acc = acc + 3; } }
        match (nd) { case Node z -> { acc = acc + z.n; } default -> { acc = -1; } }
        match (maybe) { case null -> { acc = acc + 100; } default -> { acc = acc + 200; } }
    }
    return acc;
}
function unused(int p, Node nd, int[] xs): int {
    int acc = 1;
    for (int i = 0; i < 3; i++) {
        new Node(i);
        nd.hit();
        nd.n;
        xs[1];
        acc;
        acc + p;
        -acc;
        nd isClassOf Node;
        acc++;
    }
    return acc;
}
function async awaited(int p): Promise<Int> {
    int acc = 0;
    for (int i = 0; i < 3; i++) { await one(); acc = acc + p; }
    return new Int(acc);
}
function async main(): Promise<Int> {
    int[] xs = [1, 2, 3];
    Node nd = new Node(4);
    int total = 0;
    for (int i = 0; i < 700; i++) {
        total = total + matches(i, nd, i % 2 == 0 ? null : nd) + unused(i, nd, xs);
        total = total + (await awaited(i % 5)).getValue();
        match (i % 2) { case 0 -> { total = total + 1; } default -> { total = total - 1; } }
    }
    return new Int(total + nd.hits);
}
print((await main()).getValue());
