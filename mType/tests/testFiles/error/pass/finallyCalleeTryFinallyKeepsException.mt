// MYT-572 (VM fix): a finally block that calls a method with a try/finally of
// its own (no exception inside it) must run that method to the end, then
// rethrow the original exception in its own frame. The callee's TRY_BEGIN used
// to rethrow the pending exception inside the callee, so "log end" never ran.
import * from "../../lib/exceptions/RuntimeException.mt";

class Logger {
    public function log(string text): void {
        try {
            print("log " + text);
        } finally {
            print("log end");
        }
    }
}

function work(Logger l): void {
    try {
        throw new RuntimeException("outer");
    } finally {
        l.log("cleanup");
        print("finally end");
    }
}

try {
    work(new Logger());
    print("no exception");
} catch (RuntimeException e) {
    print("caught " + e.getMessage());
}

// Expected output:
// log cleanup
// log end
// finally end
// caught outer
