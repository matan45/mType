// MYT-653: a promise records no T at run time, so every Promise mirror,
// open or closed, accepts one; other values are not Promises. A script
// cannot pass a Promise where Object is expected, so the promise here comes
// from a reflective call of the async method.
import * from "../../lib/reflect/Class.mt";

class Done { public constructor() { } }

class Job {
    public constructor() { }
    public function async run(): Promise<Done> { return new Done(); }
}

Job job = new Job();
Method run = Class::forName("Job").getDeclaredMethod("run", 0);
Object p = run.invoke(job, []);
Class closed = run.getReturnType();
Class open = Class::forName("Promise");
print("open: " + open.isInstance(p));
print("closed: " + closed.isInstance(p));
print("other closed: " + Class::forName("Promise<Job>").isInstance(p));
print("an object: " + closed.isInstance(new Done()));
print("null: " + open.isInstance(null));

// Expected output:
// open: true
// closed: true
// other closed: true
// an object: false
// null: false
