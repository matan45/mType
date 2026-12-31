// What only a waiting function holds is not collected while it waits, although
// the code that runs meanwhile makes a lot of garbage, cycles included.
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/ArrayList.mt";

class Node {
    public int n;
    public Node? next = null;
    public constructor(int n) { this.n = n; }
}

function ring(int n): Node {
    Node a = new Node(n);
    Node b = new Node(n + 1);
    a.next = b;
    b.next = a;
    return a;
}

function async holder(int n): Promise<Int> {
    Node kept = ring(n);
    ArrayList<Int> list = new ArrayList<Int>();
    for (int i = 0; i < 10; i++) { list.add(new Int(n + i)); }
    await delay(5);
    int sum = 0;
    for (Int one : list) { sum = sum + one.getValue(); }
    Node? second = kept.next;
    if (second != null) { sum = sum + second.n; }
    return sum + kept.n;
}

function garbage(int rounds): int {
    int sum = 0;
    for (int i = 0; i < rounds; i++) { sum = sum + ring(i).n % 3; }
    return sum;
}

function async main(): Promise<void> {
    Promise<Int>[] calls = new Promise<Int>[20];
    for (int i = 0; i < 20; i++) { calls[i] = holder(i * 100); }
    print("garbage " + garbage(60000));
    int wrong = 0;
    for (int i = 0; i < 20; i++) {
        int n = i * 100;
        if ((await calls[i]).getValue() != n * 12 + 46) { wrong = wrong + 1; }
        garbage(1000);
    }
    print("wrong " + wrong);
}

main();
