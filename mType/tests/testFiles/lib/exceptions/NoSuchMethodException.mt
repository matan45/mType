// NoSuchMethodException - thrown when reflection looks up a method or a
// constructor that does not exist, or that is not public when only public
// members are searched (MYT-541).
import * from "ReflectiveOperationException.mt";

class NoSuchMethodException extends ReflectiveOperationException {
    // Constructor with message
    public constructor(string msg) : super(msg) {
    }

    // Default constructor
    public constructor() : super("Method not found") {
    }

    // Convert to string
    @Override
    public function toString(): string {
        return "NoSuchMethodException: " + message;
    }
}
