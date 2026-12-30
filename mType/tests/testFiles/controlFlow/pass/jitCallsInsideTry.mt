// MYT-754: compiled calls inside of a `try`. Their arguments stand in the
// operand slots of the caller; the called function takes them over. After an
// exception the handler of the same function goes on.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/String.mt";

class Node {
    public int id;
    public constructor(int id) { this.id = id; }
}

class Pair {
    public int sum;
    public constructor(Node a, Node b, int mode) {
        a = b;
        this.sum = a.id + b.id;
        if (mode == 0) { throw new Exception("ctor " + b.id); }
    }
    public function add(Node a, int k, Node b): int {
        a = b;
        b = new Node(k);
        if (k % 6 == 0) { throw new Exception("add " + a.id); }
        return a.id + b.id + this.sum;
    }
}

interface Joins { function join(Node a, int k, Node b): int; }

function overwrite(Node a, int k, Node b, string text, Node c): int {
    a = new Node(k);
    b = a;
    if (k % 3 == 0) { throw new Exception(text + a.id + c.id); }
    return a.id + b.id + c.id;
}

function made(int k): Node {
    if (k % 5 == 0) { throw new Exception("third " + k); }
    return new Node(k);
}

function wide(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10, int a11, int a12, int a13, int a14, int a15, int a16, int a17, int a18, Node n): int {
    n = new Node(a0);
    if (a0 % 4 == 0) { throw new Exception("wide " + a18); }
    return a0 + a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8 + a9 + a10 + a11 + a12 + a13 + a14 + a15 + a16 + a17 + a18 + n.id;
}

function inCallee(int i): int {
    int got = 0;
    Node kept = new Node(i);
    try { got = overwrite(kept, i, new Node(i + 1), "s", kept); }
    catch (Exception e) { got = e.getMessage().length() + kept.id; }
    return got;
}

function inThird(int i): int {
    int got = 0;
    try { got = i + overwrite(new Node(i), i + 1, made(i), "t", new Node(2)); }
    catch (Exception e) { got = e.getMessage().length() * 100; }
    finally { got = got + 1; }
    return got;
}

function inNested(int i): int {
    try {
        return overwrite(new Node(overwrite(new Node(1), i, made(i), "a", new Node(3))), i + 1, made(i + 1), "b", new Node(4));
    }
    catch (Exception e) { return e.getMessage().length(); }
}

function inObjects(int i): int {
    int got = 0;
    try {
        Pair pair = new Pair(new Node(i), made(i), i % 4);
        got = pair.add(new Node(1), i, made(i + 2)) + pair.sum;
    }
    catch (Exception e) { got = e.getMessage().length() - 100; }
    return got;
}

function inMany(int rounds): int {
    int sum = 0;
    for (int i = 0; i < rounds; i++) {
        try { sum = sum + wide(i, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, new Node(i)); }
        catch (Exception e) { sum = sum - e.getMessage().length(); }
    }
    return sum;
}

function joiner(): Joins {
    return (a, k, b) -> { a = b; if (k % 7 == 0) { throw new Exception("lambda"); } return a.id + b.id; };
}

function inLambda(int rounds): int {
    int sum = 0;
    Joins joins = joiner();
    for (int i = 0; i < rounds; i++) {
        try { sum = sum + joins.join(new Node(i), i, made(i)); }
        catch (Exception e) { sum = sum + e.getMessage().length(); }
    }
    return sum;
}

int[] sums = new int[4];
for (int i = 0; i < 3000; i++) {
    sums[0] = sums[0] + inCallee(i);
    sums[1] = sums[1] + inThird(i);
    sums[2] = sums[2] + inNested(i);
    sums[3] = sums[3] + inObjects(i);
}
for (int i = 0; i < 4; i++) { print(sums[i]); }
print(inMany(3000));
print(inLambda(3000));
