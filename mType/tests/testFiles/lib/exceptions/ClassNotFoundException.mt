// ClassNotFoundException - thrown when a reflection lookup fails to resolve a class.
// MYT-541: a ReflectiveOperationException (still a RuntimeException).
import * from "ReflectiveOperationException.mt";

class ClassNotFoundException extends ReflectiveOperationException {
    // Constructor with message
    public constructor(string msg) : super(msg) {
    }

    // Default constructor
    public constructor() : super("Class not found") {
    }

    // Convert to string
    @Override
    public function toString(): string {
        return "ClassNotFoundException: " + message;
    }
}
