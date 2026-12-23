// IllegalStateException - thrown when a method is called at a time the receiver
// cannot honour it, such as a stream used after it was consumed (MYT-571, MYT-572).
import * from "RuntimeException.mt";

class IllegalStateException extends RuntimeException {
    // Constructor with message
    public constructor(string msg) : super(msg) {
    }

    // Default constructor
    public constructor() : super("Illegal state") {
    }

    // Convert to string
    @Override
    public function toString(): string {
        return "IllegalStateException: " + message;
    }
}
