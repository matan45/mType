// MYT-686: tests, hooks and expected exceptions that really wait. The runner
// takes one test after the other, however long each waits.
import * from "../Mtest.mt";
import * from "../../primitives/Int.mt";

public class PendingAwaitTest extends TestSuite {
    public static string text = "";
    private int prepared = 0;

    public constructor() : super() { }

    private function async later(int n): Promise<Int> { await delay(2); return n; }

    @BeforeEach
    public function async prepare(): Promise<void> {
        this.prepared = (await this.later(5)).getValue();
    }

    @AfterEach
    public function async note(): Promise<void> {
        await delay(1);
        PendingAwaitTest::text = PendingAwaitTest::text + "after ";
    }

    @Test
    public function async waitsAndPasses(): Promise<void> {
        assertEqual(this.prepared, 5);
        Promise<Int> one = this.later(1);
        Promise<Int> two = this.later(2);
        PendingAwaitTest::text = PendingAwaitTest::text + "first ";
        assertEqual((await one).getValue() + (await two).getValue(), 3);
        PendingAwaitTest::text = PendingAwaitTest::text + "ends ";
    }

    @Test(expected = "IllegalStateException")
    public function async failsAfterItsWait(): Promise<void> {
        PendingAwaitTest::text = PendingAwaitTest::text + "second ";
        await this.later(1);
        throw new IllegalStateException("expected");
    }

    @Test
    public function async seesTheOrder(): Promise<void> {
        await delay(1);
        assertEqual(PendingAwaitTest::text, "first ends after second after ");
    }

    @Test
    public function async assertsWrongAfterItsWait(): Promise<void> {
        await delay(1);
        assertEqual((await this.later(1)).getValue(), 2);
    }
}
