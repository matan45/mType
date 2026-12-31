// A constructor starts an async method of its object, which only its fields'
// readers know. The object lives until that method ends, also when the function
// that made it has returned long ago.
import { Int } from "../../lib/primitives/Int.mt";

class Trace { public static string text = ""; }

class Job {
    public int n;
    public constructor(int n) {
        this.n = n;
        this.work();
        Trace::text = Trace::text + "made" + n + " ";
    }
    public function async work(): Promise<void> {
        int before = this.n;
        await delay(1);
        Trace::text = Trace::text + "job" + before + "/" + this.n + " ";
    }
}

class Filler {
    public int n;
    public constructor(int n) { this.n = n; }
}

function start(int n): int {
    Job job = new Job(n);
    return job.n;
}

function fill(int n): int {
    Filler a = new Filler(-n);
    Filler b = new Filler(-n);
    return a.n + b.n;
}

int sum = 0;
for (int i = 1; i <= 4; i++) { sum = sum + start(i); }
for (int i = 1; i <= 50; i++) { sum = sum + fill(1); }
print(sum + " " + Trace::text);
Trace::text = "";
await delay(30);
print(Trace::text);
