// UnsupportedOperationException - thrown when an operation is not supported by
// the receiver (MYT-571).
import * from "RuntimeException.mt";

class UnsupportedOperationException extends RuntimeException {
    // Constructor with message
    public constructor(string msg) : super(msg) {
    }

    // Default constructor
    public constructor() : super("Operation not supported") {
    }

    // Convert to string
    @Override
    public function toString(): string {
        return "UnsupportedOperationException: " + message;
    }
}
