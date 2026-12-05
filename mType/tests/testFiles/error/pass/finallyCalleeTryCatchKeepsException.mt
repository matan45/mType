// MYT-572 (VM fix): a finally block that calls a method which throws and
// catches an exception of its own must still rethrow the original exception.
// The inner catch used to clear the pending exception of the outer finally.
import * from "../../lib/exceptions/RuntimeException.mt";

class Cleaner {
    public function cleanUp(): void {
        try {
            throw new RuntimeException("inner");
        } catch (RuntimeException e) {
            print("cleanUp caught " + e.getMessage());
        }
    }
}

function work(Cleaner c): void {
    try {
        throw new RuntimeException("outer");
    } finally {
        c.cleanUp();
    }
}

try {
    work(new Cleaner());
    print("no exception");
} catch (RuntimeException e) {
    print("caught " + e.getMessage());
}

// Expected output:
// cleanUp caught inner
// caught outer
