// LinkedListIterator<T> - Iterator for LinkedList<T> collections
// Efficiently iterates through linked nodes without array conversion

import * from "../Iterator.mt";
import * from "../exceptions/NoSuchElementException.mt";
import * from "../internal/Node.mt";

class LinkedListIterator<T> implements Iterator<T> {
    private Node<T>? currentNode;

    public constructor(Node<T>? headNode) {
        this.currentNode = headNode;
    }

    public function hasNext(): bool {
        return this.currentNode != null;
    }

    public function next(): T {
        // MYT-608: hasNext() is this null check; read the nullable field
        // through a checked local (a call does not narrow it).
        Node<T>? node = this.currentNode;
        if (node == null) {
            throw new NoSuchElementException("Iterator has no more elements");
        }
        T element = node.data;
        this.currentNode = node.next;
        return element;
    }

    public function close(): void {
        // No resources to clean up
    }
}
