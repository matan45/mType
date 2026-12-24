// MYT-743: the message of an uncaught exception of a subclass is reported (it
// was read when the classes were gone, so only Exception itself had one).
import * from "../../lib/exceptions/RuntimeException.mt";

class StockException extends RuntimeException {
    public constructor(string message) : super(message) {}
}

function take(int count): void { throw new StockException("only " + count + " left"); }

take(3);
