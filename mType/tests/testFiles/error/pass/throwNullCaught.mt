// A `throw` of null, an exception that was never assigned, is a
// NullPointerException at the `throw`.
import * from "../../lib/exceptions/NullPointerException.mt";
import * from "../../lib/exceptions/Exception.mt";

class Job { public Exception failure; public constructor() {} }

function fail(Job job): int {
    throw job.failure;
}
function run(Job job): string {
    try {
        fail(job);
        return "no exception";
    } catch (NullPointerException e) {
        return "NullPointerException: " + e.getMessage();
    } catch (Exception e) {
        return "Exception: " + e.getMessage();
    }
}

int nulls = 0;
Job empty = new Job();
for (int i = 0; i < 1500; i++) { if (run(empty) == "NullPointerException: Cannot throw null") { nulls = nulls + 1; } }
print(run(empty) + " " + nulls);
empty.failure = new Exception("mine");
print(run(empty));
Job none = new Job();
try { throw none.failure; } catch (Exception e) { print(e.getMessage()); print(e.getStackTrace()); }
print("done");
