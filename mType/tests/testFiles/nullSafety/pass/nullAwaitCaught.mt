// Awaiting a null is a NullPointerException too.
import * from "../../lib/exceptions/NullPointerException.mt";

class Done { public int v; public constructor(int v) { this.v = v; } }
class Job {
    public Promise<Done> pending;
    public constructor() { }
}
function async make(int v): Promise<Done> { return new Done(v); }
function async waitFor(Job job): Promise<Done> { return await job.pending; }

function async main(): Promise<Done> {
    Job job = new Job();
    int caught = 0;
    string message = "";
    for (int i = 0; i < 2000; i++) {
        try {
            Done d = await job.pending;
            print("got " + d.v);
        } catch (NullPointerException e) {
            caught++;
            message = e.getMessage();
        }
    }
    print(caught + " " + message);

    Job ready = new Job();
    ready.pending = make(3);
    int sum = 0;
    for (int i = 0; i < 2000; i++) { Done d = await waitFor(ready); sum += d.v; }
    try { await waitFor(job); } catch (NullPointerException e) { print(sum + " " + e.getMessage()); }
    return new Done(1);
}
main();
