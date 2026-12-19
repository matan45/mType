// MYT-647: VirtualMachine::invokeLambda runs an async lambda through the async
// invocation driver, which resolved its promise with the lambda's own promise:
// one await gave a Promise. The natives are registered by the test
// (ScriptApiNativeTestSuite_AsyncLambda.cpp):
//   __native__myt647_callAsync(l, x)  returns VirtualMachine::invokeLambda(l, [x])
//   __native__myt647_report(text)     hands a result back to the test
import * from "../lib/exceptions/IllegalStateException.mt";
import * from "../lib/primitives/Int.mt";

interface AsyncFunction {
    function async apply(int x): Promise<Int>;
}

AsyncFunction dbl = async x -> new Int(x * 2);
Object pending = __native__myt647_callAsync(dbl, 21);
Object got = await pending;
if (got isClassOf Int) {
    Int v = (Int) got;
    __native__myt647_report("value: " + v.getValue());
} else {
    __native__myt647_report("FAIL: one await gave a promise");
}

// A rejection still carries the original exception.
AsyncFunction failing = async x -> {
    throw new IllegalStateException("bad " + x);
};
Object rejected = __native__myt647_callAsync(failing, 5);
try {
    Object never = await rejected;
    __native__myt647_report("FAIL: resolved");
} catch (IllegalStateException e) {
    __native__myt647_report("caught: " + e.getMessage());
}
