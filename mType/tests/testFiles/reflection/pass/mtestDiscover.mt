// MYT-556: TestRunner.discover() adds every concrete class with a @Test
// method, by name, without addClass(): the abstract base suite is skipped,
// as is a class without tests, and a suite already added with addClass() is
// added once.
import * from "../../lib/mtest/Mtest.mt";

abstract class BaseSuite extends TestSuite {
    @Test
    public function inherited(): void {
        assertTrue(true);
    }
}

class AlphaTests extends TestSuite {
    @Test
    public function adds(): void {
        assertEqual(1 + 1, 2);
    }
}

class BetaTests extends BaseSuite {
    @Test
    public function multiplies(): void {
        assertEqual(2 * 3, 6);
    }
}

class NotATest {
    public constructor() { }

    public function helper(): int {
        return 1;
    }
}

TestRunner runner = new TestRunner();
runner.addClass("BetaTests");
runner.discover();
await runner.run();

// Expected output:
// [BetaTests] multiplies PASSED
// --- BetaTests: 1 passed, 0 failed, 0 skipped (1 total) ---
// [AlphaTests] adds PASSED
// --- AlphaTests: 1 passed, 0 failed, 0 skipped (1 total) ---
//
// === mtest: 2 passed, 0 failed, 0 skipped ===
// ALL PASSED
