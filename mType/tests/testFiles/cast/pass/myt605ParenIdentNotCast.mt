// MYT-605: a parenthesized name is a cast only when an operand follows the
// `)`. Every `(name)` used to be read as a cast: `n[1] > (i);` failed to
// parse, `(i) - 1` parsed as a cast of `-1`, and `(obj).get()` failed.
class Num {
    public int v;
    public constructor(int v) { this.v = v; }
    public function get(): int { return this.v; }
}

function twice(int x): int {
    return x * 2;
}

int i = 1;
int[] n = [5, 0];
bool b = n[1] > (i);
print(b);
print((i) + 1);
print((i) - 1);
print((i) == 1);
print(twice((i)));
Num obj = new Num(4);
print((obj).get());
int j = (i);
print(j);

// Expected output:
// false
// 2
// 0
// true
// 2
// 4
// 1
