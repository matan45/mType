// MYT-725: a promise is a valid argument for a Promise parameter in
// Method.invoke, Constructor.newInstance and Field.set.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Done {
    public int n;
    public constructor(int n) { this.n = n; }
    public function toString(): string { return "Done " + this.n; }
}

class Job {
    public constructor() { }
    public function async chain(Promise<Done> p): Promise<Done> { Done d = await p; return new Done(d.n + 10); }
    public function async twice(Promise<Int> p): Promise<Int> { int n = await p; return n * 2; }
    public function async maybe(Promise<Done>? p): Promise<Done> { return new Done(p == null ? 1 : 2); }
    public function async make(int n): Promise<Done> { return new Done(n); }
    public function async count(int n): Promise<Int> { return n; }
}

class Holder {
    public Promise<Done> pending;
    public constructor(Promise<Done> pending) { this.pending = pending; }
}

function attempt(Method m, Object receiver, Object?[] args): string {
    try {
        m.invoke(receiver, args);
        return "accepted";
    } catch (Exception e) {
        return e.getMessage();
    }
}

function async main(): Promise<Done> {
    Job job = new Job();
    Class jobClass = Class::forName("Job");
    Method chain = jobClass.getDeclaredMethod("chain", 1);
    Method twice = jobClass.getDeclaredMethod("twice", 1);

    print("invoke: " + await (Promise<Done>) chain.invoke(job, [job.make(1)]));
    print("inline: " + await (Promise<Int>) twice.invoke(job, [job.count(21)]));

    Class holderClass = Class::forName("Holder");
    Holder holder = (Holder) holderClass.getDeclaredConstructor(1).newInstance([job.make(3)]);
    print("newInstance: " + await holder.pending);
    holderClass.getDeclaredField("pending").set(holder, job.make(4));
    print("set: " + await holder.pending);

    print(attempt(chain, job, [new Done(1)]));
    print(attempt(chain, job, [null]));
    print(attempt(jobClass.getDeclaredMethod("maybe", 1), job, [null]));

    int total = 0;
    for (int i = 0; i < 3000; i++) {
        Done d = await (Promise<Done>) chain.invoke(job, [job.make(i % 2)]);
        total = total + d.n;
    }
    print("hot: " + total);
    return new Done(0);
}

main();
