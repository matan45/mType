// Runs PendingAwaitTest.mt; its last test fails, which the runner must notice
// although the test fails only after a wait.
import * from "./PendingAwaitTest.mt";

TestRunner runner = new TestRunner();
runner.addClass("PendingAwaitTest");
Int code = await runner.runAndReturnExitCode();
print("exit code " + code.getValue());
