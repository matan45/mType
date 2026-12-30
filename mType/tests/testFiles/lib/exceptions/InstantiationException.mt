// InstantiationException - thrown when reflection is asked to instantiate a
// class that cannot have instances: an abstract class or an array class
// (MYT-541).
import * from "ReflectiveOperationException.mt";

class InstantiationException extends ReflectiveOperationException {
    // Constructor with message
    public constructor(string msg) : super(msg) {
    }

    // Default constructor
    public constructor() : super("Cannot instantiate") {
    }

    // Convert to string
    @Override
    public function toString(): string {
        return "InstantiationException: " + message;
    }
}
