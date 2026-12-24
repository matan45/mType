// The object's own code keeps a reference to it: its constructor, a method or
// a lambda the constructor makes, or toString() called by + or an interpolation.
// None of these objects may be placed on the stack: each must still have the
// value it was built with after other objects took the freed slots.
interface Reader { function get(): int; }

class Kept {
    public static Node? last;
    public static Reader? reader;
    public static Node[] all = new Node[2];
}

class Node {
    public int n;
    public constructor(int n) { this.n = n; }
}

class InStatic extends Node {
    public constructor(int n) : super(n) { Kept::last = this; }
}

class InArray extends Node {
    public constructor(int n) : super(n) { Kept::all[1] = this; }
}

class ByMethod extends Node {
    public constructor(int n) : super(n) { this.register(); }
    private function register(): void { Kept::last = this; }
}

class ByLambda extends Node {
    public constructor(int n) : super(n) { Kept::reader = () -> this.n; }
}

class ByField extends Node {
    public Reader reader = () -> this.n;
    public constructor(int n) : super(n) { Kept::reader = this.reader; }
}

class Named {
    public static Named? last;
    public int n;
    public constructor(int n) { this.n = n; }
    public function toString(): string { Named::last = this; return "n" + this.n; }
}

function inStatic(int n): int { InStatic a = new InStatic(n); return a.n; }
function inArray(int n): int { InArray a = new InArray(n); return a.n; }
function byMethod(int n): int { ByMethod a = new ByMethod(n); return a.n; }
function byLambda(int n): int { ByLambda a = new ByLambda(n); return a.n; }
function byField(int n): int { ByField a = new ByField(n); return a.n; }
function byPlus(int n): string { Named a = new Named(n); string s = "" + a; return s; }
function byInterpolation(int n): string { Named a = new Named(n); string s = $"<{a}>"; return s; }

// Takes the slots the calls above gave back.
function noise(): int {
    InStatic? before = null;
    Node a = new Node(90);
    Named b = new Named(91);
    return a.n + b.n;
}

function last(): int { Node? k = Kept::last; return k == null ? -1 : k.n; }
function inAll(): int { Node? k = Kept::all[1]; return k == null ? -1 : k.n; }
function read(): int { Reader? r = Kept::reader; return r == null ? -1 : r.get(); }
function named(): int { Named? k = Named::last; return k == null ? -1 : k.n; }

function round(): string {
    int a = inStatic(1) + noise();
    string s = "" + last();
    a = a + inArray(2) + noise();
    s = s + " " + inAll();
    a = a + byMethod(3) + noise();
    s = s + " " + last();
    a = a + byLambda(4) + noise();
    s = s + " " + read();
    a = a + byField(5) + noise();
    s = s + " " + read();
    s = s + " " + byPlus(7);
    a = a + noise();
    s = s + " " + named();
    s = s + " " + byInterpolation(8);
    a = a + noise();
    return s + " " + named() + " " + a;
}

print(round());
string expected = round();
int same = 0;
for (int i = 0; i < 3000; i++) {
    if (round() == expected) { same = same + 1; }
}
print(same);
