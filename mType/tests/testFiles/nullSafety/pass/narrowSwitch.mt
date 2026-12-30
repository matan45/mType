// MYT-749: every case ends with a value, a `break` in a case ends the switch,
// and a case the one above falls into starts with what both know.
import * from "../../lib/exceptions/Exception.mt";
class Node {
    public int v;
    public Node? next = null;
    public constructor(int v) { this.v = v; }
    public function twice(): int { return this.v * 2; }
}

function find(int v): Node? {
    if (v < 0) { return null; }
    return new Node(v);
}

function every(int n): int {
    Node? k = null;
    switch (n) {
        case 1: k = new Node(10); break;
        case 2: k = new Node(20); break;
        default: k = new Node(30); break;
    }
    return k.v;
}

function others(string name): int {
    Node? k = find(name == "a" ? 1 : -1);
    switch (name) {
        case "a":
            if (k == null) { return -1; }
            break;
        case "b":
            k = new Node(2);
            break;
        default:
            throw new Exception("no such name: " + name);
    }
    return k.v;
}

function falls(int n): int {
    Node? k = find(-1);
    switch (n) {
        case 1: k = new Node(1);
        case 2: k = new Node(2);
    }
    return k == null ? 0 : k.v;
}

print(every(1) + " " + every(2) + " " + every(3));
print(others("a") + " " + others("b"));
print(falls(1) + " " + falls(2) + " " + falls(3));

// Expected output:
// 10 20 30
// 1 2
// 2 2 0
