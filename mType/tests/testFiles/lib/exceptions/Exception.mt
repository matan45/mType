// Base Exception class for all exceptions in mType
class Exception {
    public string message;
    public string stackTrace;
    // MYT-552: the exception that caused this one, or null. An
    // InvocationTargetException's cause is what the reflectively invoked
    // method or constructor threw.
    private Exception? cause;

    // Default constructor (MYT-552: the class used to declare two; the
    // second, this one, was the one that ran)
    public constructor() {
        message = "An exception occurred";
        stackTrace = "";
    }

    // Constructor with message
    public constructor(string msg) {
        message = msg;
        stackTrace = "";
    }

    // MYT-552: constructor with message and cause
    public constructor(string msg, Exception? cause) {
        message = msg;
        stackTrace = "";
        this.cause = cause;
    }

    // Get the exception message
    public function getMessage(): string {
        return message;
    }

    // MYT-552: the exception that caused this one, or null
    public function getCause(): Exception? {
        return cause;
    }

    // Get the stack trace
    public function getStackTrace(): string {
        return stackTrace;
    }

    // Set the stack trace (used internally by the runtime)
    public function setStackTrace(string trace): void {
        stackTrace = trace;
    }

    // Convert exception to string
    @Override
    public function toString(): string {
        return "Exception: " + message;
    }
}
