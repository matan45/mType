// MYT-538: the async flag and the compiler-synthesized equals/hashCode as
// reflection reports them. From source this passes; the .mtc run is a
// MYT-545 canary: method metadata in a .mtc has no async or synthetic flag,
// so isAsync() is false and equals/hashCode show up in getDeclaredMethods().
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";

class Done {
    public int code;

    public constructor(int code) {
        this.code = code;
    }
}

class Job {
    public int id;

    public constructor(int id) {
        this.id = id;
    }

    public function async run(): Promise<Done> {
        return new Done(0);
    }

    public function label(): string {
        return "job";
    }
}

Class c = Class::forName("Job");
print("run async=" + c.getDeclaredMethod("run", 0).isAsync());
print("label async=" + c.getDeclaredMethod("label", 0).isAsync());
Method[] declared = c.getDeclaredMethods();
print("declared count=" + declared.length);
for (int i = 0; i < declared.length; i = i + 1) {
    print("declared " + declared[i].getName());
}
// Uses the synthesized equals so the optimizer keeps it.
print("equal=" + new Job(1).equals(new Job(1)));

// Expected output:
// run async=true
// label async=false
// declared count=2
// declared run
// declared label
// equal=true
