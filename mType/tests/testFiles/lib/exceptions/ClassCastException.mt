// ClassCastException - thrown when a cast names a type the value is not (MYT-608)
import * from "RuntimeException.mt";

class ClassCastException extends RuntimeException {
    // Constructor with message
    public constructor(string msg) : super(msg) {
    }

    // Default constructor
    public constructor() : super("Class cast failed") {
    }

    // Convert to string
    @Override
    public function toString(): string {
        return "ClassCastException: " + message;
    }
}
