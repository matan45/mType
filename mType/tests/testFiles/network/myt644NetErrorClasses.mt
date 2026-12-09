// MYT-644 bootstrap: loads every network exception class (and
// RuntimeException), so net::makeNetError can find each of them.
import * from "../lib/net/exceptions/ConnectionException.mt";
import * from "../lib/net/exceptions/TimeoutException.mt";
import * from "../lib/net/exceptions/DnsException.mt";
import * from "../lib/net/exceptions/HttpException.mt";
import * from "../lib/exceptions/RuntimeException.mt";

class Myt644NetErrorClasses {
    public constructor() { }
}
