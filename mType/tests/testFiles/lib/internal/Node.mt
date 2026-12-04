// Node<T> - Internal node class for LinkedList implementation
// This is a private implementation detail shared between LinkedList and LinkedListIterator
//
// NAMES THE RUNTIME READS (MYT-569): pinned in mType/constants/StdlibContract.hpp
// (constants::stdlib::node). Rename here and there together, or the
// stdlibContractNames test in CollectionsTestSuite fails.
//   class: Node   type parameters: T   fields: data, next, prev (JSON)

class Node<T> {
    public T data;
    public Node<T>? next;
    public Node<T>? prev;

    constructor(T data) {
        this.data = data;
        this.next = null;
        this.prev = null;
    }

    constructor(T data, Node<T>? prev, Node<T>? next) {
        this.data = data;
        this.prev = prev;
        this.next = next;
    }
}
