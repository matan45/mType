// Every object here outlives the scope that made it, so none may be placed on
// the stack: each line must print the value the object was built with, also
// after other objects took the freed slots.
interface Reader { function get(): int; }

class Log {
    public int n;
    public constructor(int n) { this.n = n; }
}

class Keeper {
    public Log? kept = null;
    public constructor() { }
    public function keep(int n): void { Log a = new Log(n); kept = a; }
}

class Base {
    public Log inner;
    public constructor(Log inner) { this.inner = inner; }
}

class Derived extends Base {
    public constructor(int n) : super(new Log(n)) { }
}

Log held = new Log(0);

function byTernary(bool c): Log { Log a = new Log(1); Log b = new Log(2); Log r = c ? a : b; return r; }
function byCast(): Log { Log a = new Log(3); Log r = (Log) a; return r; }

function bySwitch(int k): Log {
    Log a = new Log(4);
    switch (k) {
        case 1: return a;
        default: return new Log(5);
    }
}

function byGlobal(): void { Log a = new Log(6); held = a; }

function byOuterLocal(): int {
    Log? last = null;
    int s = 0;
    for (int i = 0; i < 4; i++) {
        Log? prev = last;
        if (prev != null) { Log other = new Log(50); s = s * 10 + prev.n + other.n - 50; }
        Log a = new Log(i);
        last = a;
    }
    return s;
}

function byEarlierReturn(): Log? {
    Log? r = null;
    for (int i = 0; i < 4; i++) {
        if (i == 2) { return r; }
        Log a = new Log(i);
        r = a;
    }
    return null;
}

function byLambdaSwitch(): Reader {
    Log a = new Log(7);
    return () -> {
        switch (1) {
            case 1: return a.n;
            default: return 0;
        }
    };
}

function round(): string {
    Log c = byCast();
    Log s = bySwitch(1);
    byGlobal();
    int o = byOuterLocal();
    Log? e = byEarlierReturn();
    Reader l = byLambdaSwitch();
    Keeper k = new Keeper();
    k.keep(8);
    Derived d = new Derived(9);
    Log noise1 = new Log(90);
    Log noise2 = new Log(91);
    Log? kept = k.kept;
    int en = -1;
    int kn = -1;
    if (e != null) { en = e.n; }
    if (kept != null) { kn = kept.n; }
    return $"{c.n} {s.n} {held.n} {o} {en} {l.get()} {kn} {d.inner.n} {noise1.n + noise2.n}";
}

Log first = byTernary(true);
Log second = byTernary(false);
Log noise = new Log(92);
print($"{first.n} {second.n} {noise.n}");
print(round());
int same = 0;
for (int i = 0; i < 3000; i++) {
    if (round() == "3 4 6 12 1 7 8 9 181") { same = same + 1; }
}
print(same);
