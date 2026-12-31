// MYT-693: every kind of call of an async body gives its caller the pending
// promise at once: function, method, inherited and overridden method through an
// interface, super call, static method, lambda, generic method.
import { Int } from "../../lib/primitives/Int.mt";
import { String } from "../../lib/primitives/String.mt";

class Trace {
    public static string text = "";
    public static function note(string entry): void { Trace::text = Trace::text + entry + " "; }
    public static function show(string title): void { print(title + ": " + Trace::text); Trace::text = ""; }
}

interface Step { function async run(int n): Promise<Int>; }

function async free(int n): Promise<Int> { Trace::note("free"); await delay(1); Trace::note("free+"); return n; }

class Base implements Step {
    protected int factor;
    public constructor(int factor) { this.factor = factor; }
    public function async run(int n): Promise<Int> {
        Trace::note("base");
        await delay(1);
        Trace::note("base+");
        return n * this.factor;
    }
    public static function async fixed(int n): Promise<Int> {
        Trace::note("static");
        await delay(1);
        Trace::note("static+");
        return n;
    }
    public function async <T> keep(T value): Promise<T> {
        Trace::note("generic");
        await delay(1);
        Trace::note("generic+");
        return value;
    }
}

class Derived extends Base {
    public constructor() : super(3) { }
    @Override
    public function async run(int n): Promise<Int> {
        Trace::note("derived");
        Promise<Int> above = super.run(n);
        Trace::note("derived goes on");
        Int got = await above;
        Trace::note("derived+");
        return got.getValue() + 1;
    }
}

function async main(): Promise<void> {
    Base base = new Base(2);
    Step step = new Derived();
    Step lambda = async n -> { Trace::note("lambda"); await delay(1); Trace::note("lambda+"); return n * 5; };
    Promise<Int> a = free(1);
    Promise<Int> b = base.run(1);
    Promise<Int> c = step.run(1);
    Promise<Int> d = Base::fixed(1);
    Promise<Int> e = lambda.run(1);
    Promise<String> f = base.keep<String>(new String("kept"));
    Trace::show("all called");
    print((await a).getValue() + " " + (await b).getValue() + " " + (await c).getValue() + " "
        + (await d).getValue() + " " + (await e).getValue() + " " + (await f).getValue());
    Trace::show("then");
}

main();
