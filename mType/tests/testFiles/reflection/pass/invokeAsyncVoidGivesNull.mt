// MYT-647: awaiting Method.invoke of a Promise<void> method gives null, the
// method's value, not a Promise.
import * from "../../lib/reflect/Class.mt";

class Job {
    public int runs;

    public constructor() {
        this.runs = 0;
    }

    public function async run(): Promise<void> {
        this.runs = this.runs + 1;
    }
}

Job job = new Job();
Object[] none = new Object[0];
Object result = await Class::forName("Job").getDeclaredMethod("run", 0).invoke(job, none);
print("result is null: " + (result == null));
print("body ran: " + job.runs);

// Expected output:
// result is null: true
// body ran: 1
