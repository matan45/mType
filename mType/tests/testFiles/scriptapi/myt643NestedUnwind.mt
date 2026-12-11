// MYT-643: an exception inside a native call back into the VM unwinds only
// the frames that call pushed. The natives are registered by the test
// (ScriptApiNativeTestSuite_NestedUnwind.cpp):
//   __native__myt643_callLambda(l)    calls VirtualMachine::invokeLambda(l)
//   __native__myt643_swallow(l)       the same, and swallows what it throws
//   __native__myt643_callFunction(n)  calls VirtualMachine::executeFunction(n)
//   __native__myt643_report(text)     hands a result back to the test
// The handler search used to unwind the caller's frames too, and the native
// entry point put a copy of the call stack back, but not the caller's
// operand stack (its locals). The test calls one run* function per case; no
// top-level code.
import * from "../lib/exceptions/Exception.mt";
import * from "../lib/functional/Supplier.mt";
import * from "../lib/primitives/Int.mt";
import * from "../lib/reflect/Class.mt";

function thrower(): int {
    throw new Exception("thrown by thrower");
}

// The catch is in the frame that makes the native call.
function catchAroundNative(int a, int b): int {
    int local = a * 10;
    Supplier<Int> boom = () -> new Int(thrower());
    try {
        __native__myt643_callLambda(boom);
        __native__myt643_report("FAIL: no exception from the lambda");
    } catch (Exception e) {
        __native__myt643_report("caught: " + e.getMessage() + ", local=" + local + ", b=" + b);
    }
    return local + b;
}

// The native swallows the exception and the script goes on.
function swallowAroundNative(int a): int {
    int local = a + 100;
    Supplier<Int> boom = () -> new Int(thrower());
    __native__myt643_swallow(boom);
    __native__myt643_report("after the swallowed exception: local=" + local);
    return local;
}

// A host re-enters the VM by name (ScriptAPI::callFunction) inside a try.
function catchAroundReentry(int a): int {
    int local = a + 1;
    try {
        __native__myt643_callFunction("thrower");
        __native__myt643_report("FAIL: no exception from the re-entry");
    } catch (Exception e) {
        __native__myt643_report("re-entry caught: " + e.getMessage() + ", local=" + local);
    }
    return local;
}

// An exception nobody catches crosses a reflective call (Method.invoke):
// the call must not replace its trace with the caller's frames.
class Boomer {
    public constructor() { }

    public function boom(): void {
        throw new Exception("uncaught kaboom");
    }
}

function uncaughtThroughInvoke(): int {
    Object[] noArgs = new Object[0];
    Class::forName("Boomer").getDeclaredMethod("boom", 0).invoke(new Boomer(), noArgs);
    return 0;
}

// Each case runs under a frame of its own with a local, two frames below
// the native call.
function runCatch(): int {
    int outerLocal = 7;
    int sum = catchAroundNative(4, 2);
    __native__myt643_report("sum=" + sum + ", outerLocal=" + outerLocal);
    return sum;
}

function runSwallow(): int {
    int outerLocal = 7;
    int kept = swallowAroundNative(5);
    __native__myt643_report("kept=" + kept + ", outerLocal=" + outerLocal);
    return kept;
}

function runReentry(): int {
    int outerLocal = 7;
    int again = catchAroundReentry(8);
    __native__myt643_report("again=" + again + ", outerLocal=" + outerLocal);
    return again;
}
