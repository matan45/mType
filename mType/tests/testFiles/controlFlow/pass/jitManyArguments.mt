// MYT-754: calls with 17 arguments and more, each in a loop that is compiled.
class Item {
    public int id;
    public constructor(int id) { this.id = id; }
}
interface Adder {
    function add(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10, int a11, int a12, int a13, int a14, int a15, int a16): int;
}
class Sums implements Adder {
    public int s;
    public constructor(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10, int a11, int a12, int a13, int a14, int a15, int a16) { this.s = a0 + a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8 + a9 + a10 + a11 + a12 + a13 + a14 + a15 + a16; }
    @Override
    public function add(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10, int a11, int a12, int a13, int a14, int a15, int a16): int { return this.s % 7 + a0 + a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8 + a9 + a10 + a11 + a12 + a13 + a14 + a15 + a16; }
    public static function of(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10, int a11, int a12, int a13, int a14, int a15, int a16): int { return a0 + a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8 + a9 + a10 + a11 + a12 + a13 + a14 + a15 + a16; }
}
value class Total {
    public int s;
    public constructor(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10, int a11, int a12, int a13, int a14, int a15, int a16) { this.s = a0 + a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8 + a9 + a10 + a11 + a12 + a13 + a14 + a15 + a16; }
}
function add(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10, int a11, int a12, int a13, int a14, int a15, int a16): int { return a0 + a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8 + a9 + a10 + a11 + a12 + a13 + a14 + a15 + a16; }
// Called without being pasted into the caller, whose frame has no Values.
function half(int x): int { return x / 2; }
function addHalves(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10, int a11, int a12, int a13, int a14, int a15, int a16): int { return half(a0) + a1 + a2 + a3 + half(a4) + a5 + a6 + a7 + half(a8) + a9 + a10 + a11 + half(a12) + a13 + a14 + a15 + half(a16); }
function mixed(int m0, float m1, string m2, bool m3, Item m4, int m5, float m6, string m7, bool m8, Item m9, int m10, float m11, string m12, bool m13, Item m14, int m15, float m16, string m17, bool m18, Item m19, int m20, float m21, string m22, bool m23, Item m24, int m25, float m26, string m27, bool m28, Item m29, int m30, float m31, string m32, bool m33, Item m34, int m35, float m36, string m37, bool m38, Item m39): string { string s = ""; s = s + m0 + m1 + m2 + m3 + m4.id; s = s + m5 + m6 + m7 + m8 + m9.id; s = s + m10 + m11 + m12 + m13 + m14.id; s = s + m15 + m16 + m17 + m18 + m19.id; s = s + m20 + m21 + m22 + m23 + m24.id; s = s + m25 + m26 + m27 + m28 + m29.id; s = s + m30 + m31 + m32 + m33 + m34.id; s = s + m35 + m36 + m37 + m38 + m39.id; return s; }
function count(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10, int a11, int a12, int a13, int a14, int a15, int a16, int a17, int a18, int a19): int {
    if (a0 <= 0) { return a0 + a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8 + a9 + a10 + a11 + a12 + a13 + a14 + a15 + a16 + a17 + a18 + a19; }
    return 1 + count(a0 - 1, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19);
}

function functions(): int { int t = 0; for (int i = 0; i < 2000; i++) { t += add(i, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16); } return t; }
function halves(): int { int t = 0; for (int i = 0; i < 2000; i++) { t += addHalves(i, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16); } return t; }
function methods(Sums o): int { int t = 0; for (int i = 0; i < 2000; i++) { t += o.add(i, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16); } return t; }
function interfaces(Adder o): int { int t = 0; for (int i = 0; i < 2000; i++) { t += o.add(i, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16); } return t; }
function statics(): int { int t = 0; for (int i = 0; i < 2000; i++) { t += Sums::of(i, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16); } return t; }
function objects(): int { int t = 0; for (int i = 0; i < 2000; i++) { Sums o = new Sums(i, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16); t += o.s; } return t; }
function values(): int { int t = 0; for (int i = 0; i < 2000; i++) { Total o = new Total(i, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16); t += o.s; } return t; }
function lambdas(Adder l): int { int t = 0; for (int i = 0; i < 2000; i++) { t += l.add(i, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16); } return t; }
function everyType(): string { string s = ""; for (int i = 0; i < 2000; i++) { s = mixed(i + 0, 1.5, "t2", i % 2 == 1, new Item(i + 4), i + 5, 6.5, "t7", i % 2 == 0, new Item(i + 9), i + 10, 11.5, "t12", i % 2 == 1, new Item(i + 14), i + 15, 16.5, "t17", i % 2 == 0, new Item(i + 19), i + 20, 21.5, "t22", i % 2 == 1, new Item(i + 24), i + 25, 26.5, "t27", i % 2 == 0, new Item(i + 29), i + 30, 31.5, "t32", i % 2 == 1, new Item(i + 34), i + 35, 36.5, "t37", i % 2 == 0, new Item(i + 39)); } return s; }
function recursion(): int { int t = 0; for (int i = 0; i < 700; i++) { t += count(i % 5, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19); } return t; }

Sums sums = new Sums(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
Adder lambda = (a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16) -> { return a0 + a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8 + a9 + a10 + a11 + a12 + a13 + a14 + a15 + a16; };
print(functions());
print(halves());
print(methods(sums));
print(interfaces(sums));
print(statics());
print(objects());
print(values());
print(lambdas(lambda));
print(everyType());
print(recursion());
