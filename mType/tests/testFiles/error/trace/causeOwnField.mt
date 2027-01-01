// MYT-698 follow-up: a field of a class of its own that is called `cause` is
// not taken for an exception. Exception's own one is hidden then.
import * from "../../lib/exceptions/Exception.mt";

class Fault extends Exception {
    public string cause;
    public constructor(string message, string cause) : super(message, new Exception("inner")) { this.cause = cause; }
}

throw new Fault("broken", "rust");
