// MYT-724: a promise is an Object, as a Task or a CompletableFuture is: it goes
// into every Object slot, and casts, isClassOf and await agree with that.
import * from "../../lib/collections/ArrayList.mt";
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

interface Source { function next(): Promise<Done>; }

class JobSource implements Source {
    private Job job;
    public constructor(Job job) { this.job = job; }
    public function next(): Promise<Done> { return this.job.make(7); }
}

class Slot {
    public Object content;
    public constructor(Object content) { this.content = content; }
    public function put(Object o): void { this.content = o; }
}

function same(Object o): Object { return o; }
function kinds(Object o): string {
    return (o isClassOf Object) + " " + (o isClassOf Promise) + " " + (o isClassOf Promise<Done>) + " " + (o isClassOf Job);
}

function async main(): Promise<Done> {
    Job job = new Job();
    Promise<Done> p = job.make(1);

    Object local = p;
    Slot slot = new Slot(p);
    slot.put(job.make(2));
    Object[] cells = new Object[1];
    cells[0] = p;
    ArrayList<Object> list = new ArrayList<Object>();
    list.add(p);
    Object fromInterface = new JobSource(job).next();
    Object inlineForm = job.count(5);

    print("local: " + kinds(local));
    print("returned: " + kinds(same(p)));
    print("inline: " + kinds(inlineForm));
    print("other: " + kinds(job));

    Object up = (Object) p;
    Promise<Done> down = (Promise<Done>) up;
    print("same promise: " + (down == p));
    print("local: " + await (Promise<Done>) local);
    print("field: " + await (Promise<Done>) slot.content);
    print("array: " + await (Promise<Done>) cells[0]);
    print("list: " + await (Promise<Done>) list.get(0));
    print("interface: " + await (Promise<Done>) fromInterface);
    print("inline: " + await (Promise<Int>) inlineForm);

    try {
        Job wrong = (Job) up;
        print("unreachable");
    } catch (Exception e) {
        print(e.getMessage());
    }
    return new Done(0);
}

main();
