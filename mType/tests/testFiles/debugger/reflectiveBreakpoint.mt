// MYT-549 regression fixture: a breakpoint inside a method invoked
// reflectively (Method.invoke -> VirtualMachine::invokeResolved, the resolved
// interop entry) pauses. The callback calls runReflective through
// ScriptInterpreter (an interop static call), which invokes step reflectively.
// Declares classes only. (Line 16 is the breakpoint line: keep it there.)
import * from "../lib/primitives/Int.mt";
import * from "../lib/reflect/Class.mt";
class ReflectiveBreakTarget {
    public int total;

    public constructor() {
        this.total = 0;
    }

    public function step(int delta): int {
        this.total = this.total + delta;
        return this.total;
    }

    public static function runReflective(ReflectiveBreakTarget target, int delta): int {
        Method step = Class::forName("ReflectiveBreakTarget").getMethod("step", 1);
        Object[] args = new Object[1];
        args[0] = new Int(delta);
        int result = (int) step.invoke(target, args);
        return result;
    }
}
