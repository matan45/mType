// InvocationTargetException - what Method.invoke, Constructor.newInstance
// and Class.newInstance throw when the method or constructor they run
// throws (MYT-552, as in Java and C#): getCause() is the exception the
// target threw, with its own message and stack trace. Errors of the
// reflective call itself (NoSuchMethodException, IllegalAccessException,
// IllegalArgumentException, InstantiationException) are not wrapped, and an
// async target's rejected Promise carries the original exception.
//
// The runtime builds this exception natively (its constructor does not
// run) and writes `message` ("<CauseType>: <cause's message>"),
// `stackTrace` (the cause's) and `cause`.
import * from "ReflectiveOperationException.mt";

class InvocationTargetException extends ReflectiveOperationException {
    // Default constructor
    public constructor() : super("The invoked method threw an exception") {
    }

    // With the exception the target threw
    public constructor(Exception? target) : super("The invoked method threw an exception", target) {
    }

    // With the exception the target threw and a message
    public constructor(Exception? target, string msg) : super(msg, target) {
    }

    // The exception the target threw (the same as getCause())
    public function getTargetException(): Exception? {
        return this.getCause();
    }

    // Convert to string
    @Override
    public function toString(): string {
        return "InvocationTargetException: " + message;
    }
}
