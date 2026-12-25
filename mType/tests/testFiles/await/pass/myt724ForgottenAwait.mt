// MYT-724: a forgotten await. The type checker accepts a promise where an
// Object is expected (Java and C# do too), so what these lines print has to
// make the mistake visible; a typed slot still rejects it.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/json/Json.mt";
import * from "../../lib/primitives/Int.mt";

class Done {
    public int n;
    public constructor(int n) { this.n = n; }
    public function toString(): string { return "Done " + this.n; }
}

class Job {
    public constructor() { }
    public function async make(int n): Promise<Done> { return new Done(n); }
    public function async count(int n): Promise<Int> { return n; }
}

class Report {
    public Object result;
    public constructor(Object result) { this.result = result; }
}

function show(Object o): void { print("show: " + o); }

function async main(): Promise<Done> {
    Job job = new Job();
    print(job.make(1));
    print("value: " + job.make(1));
    show(job.make(1));
    show(await job.make(1));
    ArrayList<Object> list = new ArrayList<Object>();
    list.add(job.make(1));
    print(list.toString());
    // A promise has no JSON form.
    print(Json::serialize(new Report(job.make(1))));
    return new Done(0);
}

main();
