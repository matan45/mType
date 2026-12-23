// RuntimeException - base class for runtime errors
import * from "Exception.mt";

class RuntimeException extends Exception {
    // Constructor with message
    public constructor(string msg) : super(msg) {
    }

    // Default constructor
    public constructor() : super("Runtime exception occurred") {
    }

    // MYT-552: constructor with message and cause
    public constructor(string msg, Exception? cause) : super(msg, cause) {
    }

    // Convert to string
    @Override
    public function toString(): string {
        return "RuntimeException: " + message;
    }
}
