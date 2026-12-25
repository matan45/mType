// MYT-750: an argument of type `T extends An` fits what An fits, and a call on
// such a receiver is one on An: its overload, its types.
class An {
    public constructor() { }
    public function name(): string { return "an"; }
    public function name(int x): int { return x; }
    public function half(float x): float { return x / 2; }
}
function g(An x): string { return "An"; }
function g(int x): string { return "int"; }
class Q<T extends An> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function go(T x): string { return g(x); }
    public function call(): string {
        string s = this.v.name();
        int i = this.v.name(4);
        return s + i + " " + this.v.half(3);
    }
}
function <T extends An> h(T x): string { return g(x) + " " + x.name() + " " + x.half(3); }
print(new Q<An>(new An()).go(new An()) + ", " + h<An>(new An()));
print(new Q<An>(new An()).call());

// Expected output:
// An, An an 1.5
// an4 1.5
