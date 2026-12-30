// IllegalAccessException - thrown when reflection reads, writes or invokes a
// private or protected member, or writes a final field, without
// setAccessible(true) (MYT-541).
import * from "ReflectiveOperationException.mt";

class IllegalAccessException extends ReflectiveOperationException {
    // Constructor with message
    public constructor(string msg) : super(msg) {
    }

    // Default constructor
    public constructor() : super("Illegal access") {
    }

    // Convert to string
    @Override
    public function toString(): string {
        return "IllegalAccessException: " + message;
    }
}
