// MYT-602 (2): an explicit array type argument on an overloaded generic
// function. The overload filter typed array arguments as the string "array",
// so `pick<Num[]>(xs)` never matched the `T x` overload's substituted
// parameter "Num[]". Overloads still resolve as before for other calls.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

function <T> pick(T x): int { return 1; }
function <T> pick(T x, int extra): int { return 2; }

Num[] xs = new Num[3];
print(pick<Num[]>(xs));
print(pick<Num[]>(xs, 7));
print(pick<Num>(new Num(1)));

// Expected output:
// 1
// 2
// 1
