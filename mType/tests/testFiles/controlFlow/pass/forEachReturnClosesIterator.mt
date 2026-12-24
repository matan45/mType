// A return out of a for-each closes the iterator, as the end of the loop and a
// break do: after the value of the return is computed, outside the try
// statements in the loop and inside those around it.
import * from "../../lib/Iterable.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Log {
    public static string text = "";
    public static function note(string entry): void { Log::text += entry + " "; }
    public static function take(): string {
        string text = Log::text;
        Log::text = "";
        return text;
    }
}

class Steps implements Iterator<Int> {
    private string name;
    private int at = 0;
    public constructor(string name) { this.name = name; }
    public function hasNext(): bool { return this.at < 3; }
    public function next(): Int { this.at = this.at + 1; return new Int(this.at); }
    public function close(): void {
        Log::note("close:" + this.name);
        if (this.name == "broken") { throw new Exception("close failed"); }
    }
}

class Range implements Iterable<Int> {
    private string name;
    public constructor(string name) { this.name = name; }
    public function iterator(): Iterator<Int> { return new Steps(this.name); }
    public function toArray(): Int[] { return new Int[0]; }
}

class LoggedList extends ArrayList<Int> {
    public constructor() : super() {}
    @Override
    public function iterator(): Iterator<Int> { return new Steps("list"); }
}

class Pair {
    public int left;
    public constructor(int left) { this.left = left; }
}

function noted(int value): int { Log::note("value"); return value * 10; }

function first(Range range): int {
    for (Int x : range) { return noted(x.getValue()); }
    return -1;
}

function nested(): string {
    for (Int a : new Range("outer")) {
        int n = 0;
        while (n < 5) {
            n++;
            for (Int b : new Range("inner")) {
                if (b.getValue() == 2) { return "" + a.getValue() + n + b.getValue(); }
            }
        }
    }
    return "none";
}

function finallyInside(): int {
    for (Int x : new Range("a")) {
        try { return noted(x.getValue()); } finally { Log::note("finally"); }
    }
    return -1;
}

function finallyAround(): int {
    try {
        for (Int x : new Range("a")) {
            try { return noted(x.getValue()); } finally { Log::note("in"); }
        }
    } finally {
        Log::note("around");
    }
    return -1;
}

function finallyReturns(): int {
    for (Int x : new Range("a")) {
        try { return noted(x.getValue()); } finally { return 7; }
    }
    return -1;
}

function brokenInside(): string {
    for (Int x : new Range("broken")) {
        try { return "returned"; } catch (Exception e) { return "caught inside"; } finally { Log::note("finally"); }
    }
    return "none";
}

function brokenAround(): string {
    try {
        for (Int x : new Range("broken")) { return "returned"; }
    } catch (Exception e) {
        return "caught " + e.getMessage();
    } finally {
        Log::note("finally");
    }
    return "none";
}

function fromCatch(): string {
    for (Int x : new Range("a")) {
        try { throw new Exception("e" + x.getValue()); } catch (Exception e) { return e.getMessage(); }
    }
    return "none";
}

function inFinally(): string {
    try {
        Log::note("body");
    } finally {
        for (Int x : new Range("a")) { if (x.getValue() == 3) { return "from finally"; } }
    }
    return "none";
}

function fromSwitch(): string {
    for (Int x : new Range("a")) {
        switch (x.getValue()) {
            case 1: break;
            case 2: continue;
            default: return "default " + x.getValue();
        }
    }
    return "none";
}

function fromList(ArrayList<Int> list): int {
    for (Int x : list) { if (x.getValue() == 2) { return x.getValue(); } }
    return -1;
}

function nothing(): void {
    for (Int x : new Range("a")) { return; }
    Log::note("not reached");
}

function maybe(): String? {
    for (Int x : new Range("a")) { return null; }
    return new String("none");
}

function real(): float { for (Int x : new Range("a")) { return 2.5; } return 0.0; }
function truth(): bool { for (Int x : new Range("a")) { return true; } return false; }
function widened(): float { for (Int x : new Range("a")) { return x.getValue(); } return 0.0; }

function object(): Pair {
    for (Int x : new Range("a")) {
        Pair kept = new Pair(4);
        Pair local = new Pair(x.getValue());
        kept.left += local.left;
        return kept;
    }
    return new Pair(0);
}

interface Source { function get(): int; }

function lambdas(): int {
    Source inner = () -> {
        for (Int x : new Range("lambda")) { return x.getValue(); }
        return -1;
    };
    int sum = 0;
    for (Int x : new Range("around")) {
        Source leaves = () -> { return 100; };
        sum += leaves.get() + inner.get();
    }
    return sum;
}

class Counter {
    public int count = 0;
    public function next(): int {
        for (Int x : new Range("a")) { return this.count++; }
        return -1;
    }
}

function async pause(int n): Promise<Int> { return new Int(n); }

function async awaited(): Promise<Int> {
    for (Int x : new Range("async")) {
        Int y = await pause(x.getValue() + 1);
        if (y.getValue() == 3) { return y; }
    }
    return new Int(-1);
}

function show(string result): void { print(result + " | " + Log::take()); }

show("" + first(new Range("a")));
show(nested());
show("" + finallyInside());
show("" + finallyAround());
show("" + finallyReturns());
try { show(brokenInside()); } catch (Exception e) { show("thrown: " + e.getMessage()); }
show(brokenAround());
show(fromCatch());
show(inFinally());
show(fromSwitch());
show("" + fromList(new LoggedList()));
ArrayList<Int> plain = new ArrayList<Int>();
plain.add(new Int(1));
plain.add(new Int(2));
show("" + fromList(plain));
nothing();
show("nothing");
show("" + (maybe() == null));
show("" + real() + " " + truth() + " " + widened());
show("" + object().left);
show("" + lambdas());
Counter counter = new Counter();
show("" + counter.next() + counter.next() + counter.count);
Int answer = await awaited();
show("" + answer.getValue());

// The same in functions that are compiled.
string expected = "";
int same = 0;
for (int i = 0; i < 700; i++) {
    string round = first(new Range("a")) + nested() + fromSwitch() + fromList(new LoggedList()) + fromList(plain) + real() + object().left;
    try { round += first(new Range("broken")); } catch (Exception e) { round += e.getMessage(); }
    round += Log::take();
    if (i == 0) { expected = round; }
    if (round == expected) { same++; }
}
print(expected);
print(same);

