// MYT-547: lib/mtest's ExceptionName reads the exception's runtime class with
// getClass().getName() (it used to parse toString(), which named the nearest
// ancestor overriding toString), and assertThrows / @Test(expected=...)
// accept the expected class or a subclass, as JUnit does.
import * from "../../lib/mtest/Assertions.mt";
import * from "../../lib/mtest/ExceptionName.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

class QuietArgError extends IllegalArgumentException {
    public constructor(string msg) : super(msg) {
    }
}

class LoudArgError extends IllegalArgumentException {
    public constructor(string msg) : super(msg) {
    }

    public function toString(): string {
        return "Loud: " + this.getMessage();
    }
}

Exception quiet = new QuietArgError("a");
print("name: " + ExceptionName::of(quiet));
print("loud name: " + ExceptionName::of(new LoudArgError("b")));
print("matches own class: " + ExceptionName::matches(quiet, "QuietArgError"));
print("matches parent: " + ExceptionName::matches(quiet, "IllegalArgumentException"));
print("matches unrelated: " + ExceptionName::matches(quiet, "IllegalStateException"));
print("matches unknown name: " + ExceptionName::matches(quiet, "NoSuchClassAnywhere"));

assertThrows("IllegalArgumentException", () -> {
    throw new LoudArgError("c");
});
print("assertThrows parent: passed");
string failure = "";
try {
    assertThrows("IllegalStateException", () -> {
        throw new LoudArgError("d");
    });
} catch (AssertionFailedException afe) {
    failure = afe.getMessage();
}
print("assertThrows unrelated: " + failure);

// Expected output:
// name: QuietArgError
// loud name: LoudArgError
// matches own class: true
// matches parent: true
// matches unrelated: false
// matches unknown name: false
// assertThrows parent: passed
// assertThrows unrelated: expected exception IllegalStateException but got LoudArgError: d
