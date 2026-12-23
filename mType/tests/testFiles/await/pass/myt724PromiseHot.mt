// MYT-724: the same answers from compiled functions and loops.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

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

function matches(Object a, Object b): int {
    if (a.equals(b) && a.hashCode() == b.hashCode() && a isClassOf Promise) { return 1; }
    return 0;
}

function textLength(Object o): int { return ("" + o).length(); }

Job job = new Job();
Promise<Done> p = job.make(1);
Promise<Done> q = job.make(1);
int same = 0;
int other = 0;
int text = 0;
int inline = 0;
for (int i = 0; i < 6000; i++) {
    same = same + matches(p, p);
    other = other + matches(p, q);
    if (textLength(p) == p.toString().length()) { text = text + 1; }
    Object five = job.count(5);
    inline = inline + matches(five, five);
}
print(same + " " + other + " " + text + " " + inline);
