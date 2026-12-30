// ReflectiveOperationException - base class of the exceptions a reflective
// operation throws (MYT-541): a class, field, method or constructor that is
// missing, inaccessible or cannot be instantiated.
import * from "RuntimeException.mt";

class ReflectiveOperationException extends RuntimeException {
    // Constructor with message
    public constructor(string msg) : super(msg) {
    }

    // Default constructor
    public constructor() : super("Reflective operation failed") {
    }

    // MYT-552: constructor with message and cause
    public constructor(string msg, Exception? cause) : super(msg, cause) {
    }

    // Convert to string
    @Override
    public function toString(): string {
        return "ReflectiveOperationException: " + message;
    }
}
