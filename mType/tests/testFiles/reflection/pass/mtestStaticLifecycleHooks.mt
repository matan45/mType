// MYT-550: mtest runs @BeforeAll / @AfterAll as static methods, invoked with
// a null receiver (it used to route them through a shared "bootstrap"
// instance because Method.invoke needed one). A non-static hook fails the
// suite's tests with a clear message.
import * from "../../lib/mtest/Mtest.mt";

class LifecycleTest extends TestSuite {
    public static int setups = 0;
    public static int teardowns = 0;
    private int touched;

    public constructor() : super() {
        this.touched = 0;
    }

    @BeforeAll
    public static function setUpAll(): void {
        LifecycleTest::setups = LifecycleTest::setups + 1;
    }

    @AfterAll
    public static function tearDownAll(): void {
        LifecycleTest::teardowns = LifecycleTest::teardowns + 1;
    }

    @Test
    public function testSetupRanOnce(): void {
        assertEqual(LifecycleTest::setups, 1);
        this.touched = this.touched + 1;
    }

    @Test
    public function testFreshInstance(): void {
        assertEqual(this.touched, 0);
    }
}

class InstanceHookTest extends TestSuite {
    public constructor() : super() { }

    @BeforeAll
    public function notStatic(): void {
    }

    @Test
    public function testNever(): void {
    }
}

TestRunner runner = new TestRunner();
runner.addClass("LifecycleTest");
runner.addClass("InstanceHookTest");
await runner.run();
print("teardowns: " + LifecycleTest::teardowns);

// Expected output:
// [LifecycleTest] testSetupRanOnce PASSED
// [LifecycleTest] testFreshInstance PASSED
// --- LifecycleTest: 2 passed, 0 failed, 0 skipped (2 total) ---
// [InstanceHookTest] testNever FAILED -- BeforeAll failed: notStatic: @BeforeAll and @AfterAll methods must be static
// --- InstanceHookTest: 0 passed, 1 failed, 0 skipped (1 total) ---
//
// === mtest: 2 passed, 1 failed, 0 skipped ===
// FAILED: 1 tests
// teardowns: 1
