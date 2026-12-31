// MYT-687: a catch for another exception class lets the rejection pass, up to
// the top level, which reports the exception that was thrown.
import * from "../../lib/exceptions/Exception.mt";
import { Int } from "../../lib/primitives/Int.mt";

class ExceptionA extends Exception { public constructor(string m) : super(m) { } }
class ExceptionB extends Exception { public constructor(string m) : super(m) { } }

function async throwsExceptionA(): Promise<Int> {
    print("Throwing ExceptionA");
    throw new ExceptionA("Type A error");
}

function async catchWrongType(): Promise<Int> {
    print("Attempting to catch wrong type");
    try {
        return await throwsExceptionA();
    } catch (ExceptionB eb) {
        print("Caught ExceptionB");
        return 100;
    } finally {
        print("Finally");
    }
}

function async main(): Promise<Int> {
    return await catchWrongType();
}

await main();
print("never");
