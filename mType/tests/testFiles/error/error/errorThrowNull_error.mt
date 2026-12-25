// Error: a `throw` of null that nothing catches (error/pass/throwNullCaught.mt catches one)
import * from "../../lib/exceptions/Exception.mt";

function testThrowNull(): void {
    Exception? nullException = null;

    // ERROR: Cannot throw null
    throw nullException;
}

testThrowNull();
