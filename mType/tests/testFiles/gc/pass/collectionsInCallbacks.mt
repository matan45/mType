// Every callback makes enough cyclic garbage for collections to run in it,
// below the native code that calls it: Method.invoke, a constructor called by
// reflection, toString() of a concatenation. The same in callbacks of sort(),
// of a stream and of a HashMap. What is in use must not lose its references.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashMap.mt";
import { Int } from "../../lib/primitives/Int.mt";
import { String } from "../../lib/primitives/String.mt";
import { Object } from "../../lib/Object.mt";

class Node {
    public Node? other = null;
    public int n;
    public constructor(int n) { this.n = n; }
}

function churn(int pairs): void {
    for (int i = 0; i < pairs; i++) {
        Node a = new Node(i);
        Node b = new Node(i);
        a.other = b;
        b.other = a;
    }
}

function pair(int n): Node {
    Node a = new Node(n);
    Node b = new Node(n + 1);
    a.other = b;
    b.other = a;
    return a;
}

function isWhole(Node node): bool {
    Node? other = node.other;
    if (other == null) { return false; }
    return other.n == node.n + 1 && other.other == node;
}

class Key {
    public Node node;
    public constructor(int n) { this.node = pair(n); }
    @Override
    public function hashCode(): int { churn(200); return this.node.n % 3; }
    public function equals(Object? that): bool {
        churn(200);
        if (that isClassOf Key) { return ((Key) that).node.n == this.node.n; }
        return false;
    }
}

class Worker {
    public Node own;
    public constructor(Node given) {
        churn(3000);
        this.own = given;
    }
    public function work(Node given): String {
        churn(3000);
        return new String(isWhole(given) + " " + isWhole(this.own));
    }
    @Override
    public function toString(): string {
        churn(3000);
        return "worker of " + this.own.n + " " + isWhole(this.own);
    }
}

ArrayList<Node> nodes = new ArrayList<Node>();
for (int i = 0; i < 60; i++) { nodes.add(pair((i * 37) % 60)); }

nodes.sort((a, b) -> { churn(60); return a.n - b.n; });
bool sorted = true;
int whole = 0;
for (int i = 0; i < nodes.size(); i++) {
    Node node = nodes.get(i);
    if (node.n != i) { sorted = false; }
    if (isWhole(node)) { whole++; }
}
print("sort: " + sorted + " " + whole);

int streamed = nodes.stream()
    .filter(node -> { churn(100); return node.n % 2 == 0; })
    .map(node -> { churn(100); return pair(node.n * 10); })
    .filter(node -> { churn(100); return isWhole(node); })
    .count();
print("stream: " + streamed);

HashMap<Key, Node> map = new HashMap<Key, Node>();
for (int i = 0; i < 30; i++) { map.put(new Key(i), pair(100 + i)); }
int found = 0;
for (int i = 0; i < 30; i++) {
    Node? node = map.get(new Key(i));
    if (node != null && node.n == 100 + i && isWhole(node)) { found++; }
}
print("map: " + found);

Class type = Class::forName("Worker");
Worker worker = (Worker) type.getConstructor(1).newInstance([pair(8)]);
print("invoke: " + type.getMethod("work", 1).invoke(worker, [pair(4)]));
print("text: " + worker);
