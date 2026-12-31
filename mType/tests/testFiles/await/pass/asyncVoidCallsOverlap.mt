// Promise<void>: functions, a method and lambdas that end after a wait, some
// with a bare return, some at the end of their body.
import { Int } from "../../lib/primitives/Int.mt";

interface Act { function run(int n): void; }
interface Job { function async run(int n): Promise<void>; }

class Trace { public static string text = ""; }
function note(string entry): void { Trace::text = Trace::text + entry + " "; }

function async early(int n): Promise<void> {
    await delay(1);
    if (n > 1) { note("early" + n); return; }
    await delay(40);
    note("end" + n);
}

class Worker {
    private string name = "worker";
    public function async work(): Promise<void> { await delay(1); note(this.name); }
}

function async main(): Promise<void> {
    Act act = async n -> { await delay(1); note("act" + n); };
    Job job = async n -> { if (n == 0) { return; } await delay(1); note("job" + n); };
    Promise<void> a = early(1);
    Promise<void> b = early(2);
    Promise<void> c = new Worker().work();
    act.run(3);
    Promise<void> d = job.run(4);
    Promise<void> e = job.run(0);
    note("called");
    await e;
    note("e");
    await a;
    await b;
    await c;
    await d;
    print(Trace::text);
}

main();
