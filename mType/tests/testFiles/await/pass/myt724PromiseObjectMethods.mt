// MYT-724: Object's methods on a promise. equals is what == answers, hashCode
// agrees with it, and toString is the text print and + show.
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

function async main(): Promise<Done> {
    Job job = new Job();
    Promise<Done> p = job.make(1);
    Promise<Done> q = job.make(1);
    Object o = p;

    print(p.toString());
    print(p);
    print("text: " + p + " / " + o);
    print("equals: " + p.equals(p) + " " + o.equals(p) + " " + p.equals(q) + " " + p.equals(new Done(1)));
    print("hash: " + (p.hashCode() == o.hashCode()) + " " + (p.hashCode() == hashCode(p)));

    Promise<Int> five = job.count(5);
    Object fiveAgain = job.count(5);
    print("inline: " + five.toString() + " " + five.equals(five));
    print("contract: " + (!five.equals(fiveAgain) || five.hashCode() == fiveAgain.hashCode()));

    Promise<Done>? none = null;
    print("safe call: " + (none?.toString() == null));
    return new Done(0);
}

main();
