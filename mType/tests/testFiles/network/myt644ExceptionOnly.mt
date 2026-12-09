// MYT-644 bootstrap: loads Exception and no network exception class, so
// net::makeNetError falls back to it.
import * from "../lib/exceptions/Exception.mt";

class Myt644ExceptionOnly {
    public constructor() { }
}
