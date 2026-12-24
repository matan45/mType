// An object is no condition: this used to compile and to be true for every
// object, also for null.
class Node {
    public Node? next = null;
    public constructor() {}
}

Node n = new Node();
if (n.next) {
    print("has a next node");
}
