// MYT-552 AC5: lib/mtest classifies what a test threw, not the
// InvocationTargetException the reflective call wraps it in: an assertion
// failure reports its message, @Test(expected=...) matches the thrown type,
// and an unexpected exception names its own type.
import * from "../../lib/mtest/Mtest.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

class CauseTest extends TestSuite {
    public constructor() : super() { }

    // Thrown directly: what Assertions throws (assertTrue's own message
    // reads "<object>" at present, a separate defect).
    @Test
    public function testAssertionFails(): void {
        throw new AssertionFailedException("values differ");
    }

    @Test(expected = "IllegalStateException")
    public function testExpectedThrows(): void {
        throw new IllegalStateException("as expected");
    }

    @Test
    public function testUnexpected(): void {
        throw new IllegalStateException("surprise");
    }
}

TestRunner runner = new TestRunner();
runner.addClass("CauseTest");
await runner.run();

// Expected output:
// [CauseTest] testAssertionFails FAILED -- values differ
// [CauseTest] testExpectedThrows PASSED  (expected=IllegalStateException)
// [CauseTest] testUnexpected FAILED -- unexpected IllegalStateException: surprise
// --- CauseTest: 1 passed, 2 failed, 0 skipped (3 total) ---
//
// === mtest: 1 passed, 2 failed, 0 skipped ===
// FAILED: 2 tests
