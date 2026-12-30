// TestSuite — marker base class for mtest test classes. Subclass it so the
// runner knows a class is a suite; hook methods are still discovered via
// @BeforeEach / @AfterEach / @BeforeAll / @AfterAll annotations, not by name.
// The empty no-arg constructor lets TestRunner instantiate subclasses
// reflectively (fresh instance per test).
//
// Lifecycle note: TestRunner creates a *fresh* instance for every @Test;
// @BeforeAll / @AfterAll hooks are static methods (MYT-550) and run with no
// instance. For state that must persist across tests, use static fields.
public class TestSuite {
    public constructor() { }
}
