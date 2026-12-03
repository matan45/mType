// MYT-608: an uncaught user exception names its message as well as its type:
// "User exception thrown: MytSentinel608: boom". The suite pins that text.
import * from "../../lib/exceptions/Exception.mt";

class MytSentinel608 extends Exception {
    public constructor(string msg): super(msg) {
    }
}

function main(): void {
    throw new MytSentinel608("boom");
}

main();
