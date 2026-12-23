// Generated equality in a hot loop: the class check is a native call whose
// result is negated or tested at once, also in compiled code.
class Leaf {
    public int n;
    public constructor(int n) { this.n = n; }
}

@Data
class Point {
    public int x;
    public Leaf leaf;
    public constructor(int x, Leaf leaf) { this.x = x; this.leaf = leaf; }
    public function other(Object o): bool { if (!__sameClass(this, o)) { return true; } return false; }
}

// An object of another class never equals; its cast must not be reached.
function otherClass(int n): int {
    int count = 0;
    Point p = new Point(3, new Leaf(0));
    Object o = new Leaf(0);
    for (int i = 0; i < n; i++) {
        if (p.equals(o)) { count = count + 1; }
        if (p.other(o)) { count = count + 10; }
    }
    return count;
}

function direct(int n): int {
    int count = 0;
    Object p = new Point(3, new Leaf(0));
    Object o = new Leaf(0);
    for (int i = 0; i < n; i++) {
        if (__sameClass(p, o)) { count = count + 1; }
        if (!__sameClass(p, o)) { count = count + 10; }
        if (__sameClass(p, p)) { count = count + 100; }
    }
    return count;
}

print(otherClass(3000));
print(direct(3000));
