// MYT-749: an assignment of a value that cannot be null counts like a check:
// a call through a function, an interface, a lambda or await, another
// assignment, a conditional.
import * from "../../lib/primitives/Int.mt";
class Node {
    public int v;
    public Node? next = null;
    public constructor(int v) { this.v = v; }
    public function with(Node? _o): Node { return this; }
}
function find(int v): Node? {
    if (v < 0) { return null; }
    return new Node(v);
}
function eat(Node? o): int { return o == null ? 0 : o.v; }

interface Supply { function get(): Node; }
interface Make<T> { function get(): T; }
class Fixed implements Supply {
    public constructor() { }
    public function get(): Node { return new Node(2); }
}
class Holder {
    public Node? held = null;
    public constructor() { }
    public function fill(): int { this.held = new Node(8); return this.held.v; }
}
function make(int v): Node { return new Node(v); }
function <T> same(T value): T { return value; }
function async later(int v): Promise<Node> { return new Node(v); }

function plain(Supply supply, Node given): string {
    Node? a = null;
    a = make(1);
    string all = "" + a.v;
    a = null;
    a = supply.get();
    all = all + " " + a.v;
    a = null;
    Node? b = null;
    a = (b = given);
    all = all + " " + a.v + b.v;
    a = null;
    a = same(given);
    all = all + " " + a.v;
    a = null;
    a = given.v > 2 ? given : make(9);
    all = all + " " + a.v;
    Make<Node> maker = () -> new Node(5);
    Node? c = null;
    c = maker.get();
    all = all + " " + eat(c);
    return all;
}

function async awaited(): Promise<Int> {
    Node? a = null;
    a = await later(6);
    return a.v;
}

function row(): int {
    Holder holder = new Holder();
    holder.held = make(7);
    return holder.held.v + holder.fill();
}

function async run(): Promise<void> {
    print(plain(new Fixed(), new Node(3)));
    print(await awaited());
    print(row());
}
run();
