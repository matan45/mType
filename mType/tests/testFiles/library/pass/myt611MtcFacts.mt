// MYT-611: source of the .mtc / .mtcLib format v16 tests
// (tests/suites/LibraryTestSuite_FormatV16.cpp). The tests compile this file
// to bytecode, load it back and call the probe functions; each probe returns
// what the same call returns when the file runs from source.

// No declared constructor: the implicit one runs the field initializers.
class P { public int x = 5; public string s = "hi"; }
class Q extends P { public int y = 7; }

// A constructor that only copies its parameters (the `new` fast path).
class Point {
    public int x;
    public int y;
    public constructor(int px, int py) { this.x = px; this.y = py; }
}

class Hidden {
    public int v;
    private constructor(int v) { this.v = v; }
    public static function make(int v): Hidden { return new Hidden(v); }
}

class Node {
    public int id;
    public Node? next;
    public constructor(int id) { this.id = id; }
    public function find(int wanted): Node? {
        if (this.id == wanted) { return this; }
        return null;
    }
    public function self(): Node { return this; }
    // MYT-596 (format v17): a parameter's declared `?` is recorded.
    public function link(Node? other, int weight): void { this.next = other; }
}

interface Finder {
    function find(int wanted): Node?;
    function count(): int;
    // MYT-615 (format v17): a parameter's declared `?` is recorded.
    function accept(Node? candidate, int limit): bool;
}

function scale(float f, string tag): float { return f * 2.0; }
function label(string s, int n): string { return s + n; }

function initializers(): int {
    P p = new P();
    Q q = new Q();
    int result = p.x * 100 + q.x + q.y;
    if (p.s == "hi") { result = result + 1000; }
    return result;
}

function typedParams(): int {
    float t = 0.0;
    string last = "";
    for (int i = 0; i < 300; i = i + 1) {
        t = t + scale(1.5, "a");
        last = label("v", i);
    }
    int result = (int) t;
    if (last == "v299") { result = result + 1000; }
    return result;
}

function points(): int {
    int total = 0;
    for (int i = 0; i < 300; i = i + 1) {
        Point p = new Point(i, 2);
        total = total + p.x + p.y;
    }
    return total;
}

function hidden(): int {
    return Hidden::make(4).v;
}
