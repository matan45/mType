// Error: two calls fail while the program's own code waits in blockOn. That
// code may still handle a failure, so none is reported before it has ended.
// It handles one of them; the other one ends the program then.

import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/RuntimeException.mt";
import * from "../../lib/primitives/Int.mt";

function async fails(string why): Promise<Int> {
    await delay(1);
    throw new RuntimeException(why);
}

function async slow(): Promise<Int> {
    await delay(50);
    return new Int(7);
}

Promise<Int> handled = fails("handled later");
fails("nobody awaits this");
string log = "waited for " + blockOn(slow()).getValue();
try {
    blockOn(handled);
} catch (RuntimeException e) {
    log = log + ", caught " + e.getMessage();
}
if (log != "waited for 7, caught handled later") {
    throw new Exception("the program's own code should go on, got: " + log);
}
