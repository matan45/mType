// Error: a `throw` of null that nothing catches (error/pass/throwNullCaught.mt catches one).
// The compiler refuses the null it knows of: here it is a field nobody assigned.
import * from "../../lib/exceptions/Exception.mt";

class Job { public Exception failure; public constructor() {} }

function testThrowNull(): void {
    Job job = new Job();

    // ERROR: Cannot throw null
    throw job.failure;
}

testThrowNull();
