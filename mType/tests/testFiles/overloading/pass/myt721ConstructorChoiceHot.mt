import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
class A { }
class B extends A { }

class Node {
    public int kind;
    public constructor(A a) { this.kind = 1; }
    public constructor(B b) { this.kind = 2; }
    public constructor(int i) { this.kind = i; }
}

class Leaf extends Node {
    public constructor(B b) : super(b) { }
    public constructor(A a) : super(a) { }
}

function sum(int n): int {
    A a = new B();
    B b = new B();
    int total = 0;
    for (int i = 0; i < n; i++) {
        total += new Node(a).kind;
        total += new Node(b).kind * 10;
        total += new Leaf(a).kind * 100;
        total += new Leaf(b).kind * 1000;
        Node kept = new Node(3);
        total += kept.kind * 100000;
    }
    return total;
}

function main(): void {
    int total = 0;
    for (int round = 0; round < 50; round++) {
        total += sum(200);
    }
    print(total);
}

main();
