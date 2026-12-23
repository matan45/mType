// MYT-726: cycles that run through inherited fields end, and data that differs
// next to the cycle is seen.
class Link {
    public string name;
    public Link? next;
    public constructor(string name) { this.name = name; this.next = null; }
}

class Node extends Link {
    public string note;
    public constructor(string name, string note): super(name) { this.note = note; }
}

function self(string name): Node {
    Node n = new Node(name, "s");
    n.next = n;
    return n;
}

function pair(string first, string second): Node {
    Node a = new Node(first, "p");
    Node b = new Node(second, "p");
    a.next = b;
    b.next = a;
    return a;
}

Node one = self("a");
print("itself: " + one.equals(one) + " " + (one.hashCode() == one.hashCode()));
print("self cycles: " + one.equals(self("a")) + " " + one.equals(self("b")));
print("same hash: " + (one.hashCode() == self("a").hashCode()));
print("pairs: " + pair("a", "b").equals(pair("a", "b")) + " " + pair("a", "b").equals(pair("a", "c")));
