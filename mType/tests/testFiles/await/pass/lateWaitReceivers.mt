import * from "../../lib/primitives/Int.mt";

// The wait begins below a method, an interface method, a lambda and a
// constructor that compiled code called, and several compiled calls deep.
function async step(int i): Promise<Int> {
    if (i >= 300) { await delay(1); }
    return new Int(i);
}

interface Source { function async next(int i): Promise<Int>; }

class Twice implements Source {
    private int factor = 2;
    public function async next(int i): Promise<Int> {
        Int v = await step(i);
        return new Int(v.getValue() * this.factor);
    }
}

class Thrice implements Source {
    public int calls = 0;
    public function async next(int i): Promise<Int> {
        this.calls = this.calls + 1;
        Int v = await step(i);
        return new Int(v.getValue() * 3);
    }
}

class Holder {
    public int before;
    public Promise<Int> held;
    public int after;
    public constructor(int i) {
        this.before = i;
        this.held = step(i);
        this.after = i + 1;
    }
}

interface Fn { function call(int i): Promise<Int>; }

function async viaClass(Twice t, int i): Promise<Int> {
    int base = i + 5;
    return new Int(base + (await t.next(i)).getValue());
}

function async viaInterface(Source s, int i): Promise<Int> {
    int base = i + 7;
    return new Int(base + (await s.next(i)).getValue());
}

function async viaLambda(Fn f, int i): Promise<Int> {
    int base = i + 11;
    return new Int(base + (await f.call(i)).getValue());
}

function async viaConstructor(int i): Promise<Int> {
    Holder h = new Holder(i);
    int value = (await h.held).getValue();
    return new Int(value + h.before + h.after);
}

function async deep3(int i): Promise<Int> { return new Int((await step(i)).getValue() + 1); }
function async deep2(int i): Promise<Int> { return new Int((await deep3(i)).getValue() + 10); }
function async deep1(int i): Promise<Int> { return new Int((await deep2(i)).getValue() + 100); }

function async main(): Promise<Int> {
    Twice twice = new Twice();
    Thrice thrice = new Thrice();
    Source[] sources = new Source[2];
    sources[0] = twice;
    sources[1] = thrice;
    Fn f = i -> step(i);
    int wrong = 0;
    for (int i = 0; i < 310; i++) {
        int a = (await viaClass(twice, i)).getValue();
        int b = (await viaInterface(sources[i % 2], i)).getValue();
        int c = (await viaLambda(f, i)).getValue();
        int d = (await viaConstructor(i)).getValue();
        int e = (await deep1(i)).getValue();
        int factor = 2 + i % 2;
        if (a != 3 * i + 5 || b != i + 7 + factor * i || c != 2 * i + 11 || d != 3 * i + 1 || e != i + 111) {
            wrong = wrong + 1;
            print("wrong at " + i + ": " + a + " " + b + " " + c + " " + d + " " + e);
        }
    }
    print("wrong: " + wrong + ", interface calls: " + thrice.calls);
    return new Int(0);
}
await main();
