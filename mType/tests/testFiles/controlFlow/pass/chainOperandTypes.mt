// The operands of one chain have types that depend on where they stand: the
// null checks to their left, a lambda's parameter, a generic binding.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

class Node {
    public Node? next;
    public int v;
    public Int boxed;
    public constructor(int value, Node? after) {
        this.v = value;
        this.boxed = new Int(value);
        this.next = after;
    }
}

class Cell<T> {
    private T item;
    public constructor(T item) { this.item = item; }
    public function get(): T { return this.item; }
}

interface IntToInt {
    function apply(int x): int;
}

interface NodeToInt {
    function apply(Node n): int;
}

function count(Node? a, Node? b): string {
    if (a != null && a.next != null && a.v + a.boxed + 1 > 2 && b != null && a.v + b.v + b.boxed > 3) {
        return "both " + (a.v + b.v) + " " + a.boxed + b.boxed;
    }
    if (a == null || a.next == null || a.v + a.next.v + a.next.boxed < 0 || b == null) {
        return "guard " + (a == null) + (b == null);
    }
    return "none";
}

function main(): void {
    Node last = new Node(2, null);
    Node first = new Node(1, last);
    print(count(first, last));
    print(count(last, first));
    print(count(null, first));
    print(count(first, null));

    // Each chain mixes int, float, box and string; its type changes on the way.
    Int box = new Int(4);
    int i = 3;
    float f = 0.5;
    print(i + i * i - box + box * box);
    print(i + i + f + i + box);
    print(i + i + "s" + i + i + f + box);
    print("" + (i + i) + (box + box) + (f + i));
    print(i + box > i + i && box == 4 && i + i + i != 9 || box > i);

    // The same parameter name has another type in each lambda.
    IntToInt twice = x -> x + x + 1;
    NodeToInt sum = x -> x.v + x.boxed + x.v;
    print(twice.apply(5) + sum.apply(last) + twice.apply(1) + sum.apply(first));

    Cell<Int> ints = new Cell<Int>(new Int(6));
    Cell<String> strings = new Cell<String>(new String("t"));
    print(ints.get() + ints.get() + ints.get());
    print(strings.get() + strings.get() + ints.get() + 1);
    print(ints.get() + 1 + i + strings.get() + i + 1);
}

main();
