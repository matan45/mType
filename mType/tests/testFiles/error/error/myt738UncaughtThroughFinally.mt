// MYT-738: an uncaught exception that finally blocks let wait is reported with
// the place and the calls of its throw.
import * from "../../lib/exceptions/RuntimeException.mt";

function check(int n): void {
    if (n == 0) { throw new RuntimeException("no rounds"); }
}

function run(int n): void {
    try {
        check(n);
    } finally {
        try { print("cleaning"); } finally { print("cleaned"); }
    }
}

try {
    run(0);
} finally {
    print("end");
}
