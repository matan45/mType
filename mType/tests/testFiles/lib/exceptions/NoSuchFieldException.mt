// NoSuchFieldException - thrown when reflection looks up a field that does not
// exist, or that is not public when only public fields are searched (MYT-541).
import * from "ReflectiveOperationException.mt";

class NoSuchFieldException extends ReflectiveOperationException {
    // Constructor with message
    public constructor(string msg) : super(msg) {
    }

    // Default constructor
    public constructor() : super("Field not found") {
    }

    // Convert to string
    @Override
    public function toString(): string {
        return "NoSuchFieldException: " + message;
    }
}
