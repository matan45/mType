// MYT-754: a function that creates lambdas is compiled when they only read its
// variables. A lambda sees what the function assigns after it was made, and a
// variable of a loop body has a value for each round.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Source { function get(): int; }
interface Change { function apply(int a): int; }
interface Action { function run(): void; }

class Box
{
    private int k;

    public constructor(int k) { this.k = k; }

    private function hidden(): int { return this.k * 2; }

    public function adder(int d): Source { return () -> this.hidden() + d; }
}

class SubBox extends Box
{
    public constructor(int k) : super(k) {}
}

class Holder<T>
{
    private T value;

    public constructor(T value) { this.value = value; }

    public function holds(Object other): int
    {
        Change sign = x -> { if (other isClassOf T) { return x; } return -x; };
        return sign.apply(1);
    }
}

function plus(int a): Source { return () -> a + 1; }

function assignedLater(int a): int
{
    int v = a;
    Source read = () -> v;
    v = v + 5;
    int first = read.get();
    v = v * 2;
    return first * 1000 + read.get();
}

function eachRound(int n): int
{
    Source[] all = new Source[n];
    for (int i = 0; i < n; i++)
    {
        int c = i * 3;
        all[i] = () -> c + 1;
    }
    int sum = 0;
    for (int i = 0; i < n; i++) { sum = sum * 7 % 100003 + all[i].get(); }
    return sum;
}

function nested(int a): int
{
    int b = a;
    Change outer = x -> { Change inner = y -> y + b + x; return inner.apply(10); };
    b = b + 1;
    return outer.apply(100);
}

function readInLoop(int n): int
{
    int t = 0;
    Source read = () -> t;
    int sum = 0;
    for (int i = 0; i < n; i++)
    {
        t = t + i;
        sum = (sum + read.get()) % 1000003;
    }
    return sum;
}

// Every call has variables of its own.
function recursive(int n): int
{
    int v = n;
    Source read = () -> v;
    int below = n > 0 ? recursive(n - 1) : 0;
    v = v + 1;
    return below * 3 % 10007 + read.get();
}

function inHandlers(int n): string
{
    int v = n;
    Source read = () -> { if (v > 3) { throw new Exception("big " + v); } return v; };
    string text = "";
    try
    {
        v = v + 1;
        text = "" + read.get();
    }
    catch (Exception e)
    {
        v = -v;
        text = e.getMessage() + " " + read.get();
    }
    finally
    {
        v = 0;
        text = text + " " + read.get();
    }
    return text;
}

function ofEveryKind(int a, float f, bool b, string s): string
{
    float g = f;
    bool c = b;
    string t = s;
    Source all = () -> { print("" + (a + 1) + " " + g + " " + c + " " + t); return 0; };
    g = g + 0.5;
    c = !c;
    t = t + "!";
    if (a == 399) { all.get(); }
    return t;
}

// Lambdas that assign: these stay in the interpreter.
function assigns(int n): int
{
    int sum = 0;
    Action add = () -> { sum = sum + n; };
    add.run();
    add.run();
    sum = sum + 1;
    add.run();
    return sum;
}

function innerAssigns(int a): int
{
    int b = a;
    Action twice = () -> { Action once = () -> { b = b + 1; }; once.run(); once.run(); };
    twice.run();
    return b;
}

function line(int i): string
{
    Box box = new SubBox(i);
    Holder<Int> holder = new Holder<Int>(new Int(1));
    return plus(i).get() + " " + assignedLater(i) + " " + eachRound(6) + " " + nested(i) + " " + readInLoop(20) + " "
        + recursive(5) + " " + inHandlers(i % 6) + " " + box.adder(3).get() + " " + holder.holds(new Int(4)) + " "
        + holder.holds(new Exception("x")) + " " + ofEveryKind(i, 1.5, i % 2 == 0, "s") + " " + assigns(i) + " "
        + innerAssigns(i);
}

string last = "";
for (int i = 0; i < 400; i++)
{
    last = line(i);
    if (i % 97 == 0) { print(last); }
}
print(last);
print(readInLoop(5000));

// A loop at script scope that makes lambdas, while another one holds a variable.
int t = 0;
Source live = () -> t;
int sum = 0;
for (int i = 0; i < 3000; i++)
{
    t = t + 1;
    int c = i;
    Source one = () -> c;
    sum = (sum + live.get() + one.get()) % 1000003;
}
print(sum);

// A lambda that comes after a loop does not matter to it, one that comes round
// again does.
int late = 0;
for (int i = 0; i < 2000; i++) { late = late + i; }
Source readLate = () -> late;
late = late + 1;
print(readLate.get());
int again = 0;
Source[] kept = new Source[3];
int seen = 0;
for (int round = 0; round < 3; round++)
{
    for (int i = 0; i < 900; i++)
    {
        again = again + 1;
        if (round > 0) { seen = (seen + kept[round - 1].get()) % 1000003; }
    }
    kept[round] = () -> again;
}
print(seen + " " + again);
