// A function goes on where the script waits, not where it was called: called
// from the bottom of a recursion, from inside a string concatenation that runs
// toString, and from a hot one; its variables move with it.
import { Int } from "../../lib/primitives/Int.mt";

class Trace { public static string text = ""; }

function async body(int a, int b, int c): Promise<Int> {
    int x = a * 100;
    string name = "n" + b;
    await delay(1);
    int y = b * 10;
    await delay(1);
    Trace::text = Trace::text + name + " ";
    return x + y + c;
}

function deep(int depth, int n): Promise<Int> {
    int one = depth * 2;
    int two = one + 1;
    if (depth == 0) { return body(n, n + 1, n + 2); }
    Promise<Int> call = deep(depth - 1, n);
    if (one + 1 != two) { print("lost a local at " + depth); }
    return call;
}

class Label {
    public int n;
    public Promise<Int>? call = null;
    public constructor(int n) { this.n = n; }
    @Override
    public function toString(): string {
        Promise<Int> started = body(this.n, this.n + 1, this.n + 2);
        this.call = started;
        return "label" + this.n;
    }
}

function async shallow(int n): Promise<Int> { return await body(n, n + 1, n + 2); }

function async main(): Promise<void> {
    Promise<Int> a = deep(50, 1);
    Promise<Int> b = deep(3, 2);
    Label label = new Label(3);
    print("text <" + label + ">, " + Trace::text);
    Promise<Int> d = shallow(4);
    Promise<Int>? c = label.call;
    if (c == null) { return; }
    int first = (await a).getValue();
    print(first + " " + (await b).getValue() + " " + (await c).getValue() + " " + (await d).getValue());
    print(Trace::text);
}

main();
