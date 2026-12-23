// NoSuchElementException - thrown when an element is requested that does not exist:
// first/last/pop/peek/dequeue on an empty collection, or next() on an exhausted
// iterator (MYT-571).
import * from "RuntimeException.mt";

class NoSuchElementException extends RuntimeException {
    // Constructor with message
    public constructor(string msg) : super(msg) {
    }

    // Default constructor
    public constructor() : super("No such element") {
    }

    // Convert to string
    @Override
    public function toString(): string {
        return "NoSuchElementException: " + message;
    }
}
