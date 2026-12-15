// MYT-549 regression fixture: a breakpoint inside a method invoked
// reflectively (__reflect_invokeMethod -> VirtualMachine::invokeMethod, the
// resolved interop entry) pauses. The callback calls runReflective through
// ScriptInterpreter (an interop static call), which invokes step reflectively.
// Declares classes only.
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
        int[] args = new int[1];
        args[0] = delta;
        int result = __reflect_invokeMethod(target, step.getNativeHandle(), args, true);
        return result;
    }
}
