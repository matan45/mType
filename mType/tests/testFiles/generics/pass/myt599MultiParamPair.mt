// MYT-599: an array type argument next to a plain one. The `new` path writes
// `Pair<Num[],Num>` (no space) while the declaration says `Pair<Num[], Num>`;
// both must name the same type in the assignment and the return.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Pair<A, B> {
    private A first;
    private B second;
    public constructor(A first, B second) {
        this.first = first;
        this.second = second;
    }
    public function getFirst(): A { return this.first; }
    public function getSecond(): B { return this.second; }
}

function mkPair(): Pair<Num[], Num> {
    Num[] a = new Num[3];
    return new Pair<Num[], Num>(a, new Num(8));
}

Num[] a = new Num[2];
Pair<Num[], Num> p = new Pair<Num[], Num>(a, new Num(7));
Num[] first = p.getFirst();
Num second = p.getSecond();
print(first.length);
print(second.v);
Pair<Num[], Num> q = mkPair();
Num[] qFirst = q.getFirst();
Num qSecond = q.getSecond();
print(qFirst.length);
print(qSecond.v);

// Expected output:
// 2
// 7
// 3
// 8
