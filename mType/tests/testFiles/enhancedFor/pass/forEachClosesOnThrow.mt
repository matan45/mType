// MYT-754: an exception that leaves a for-each closes the iterator, once, before
// a catch or finally around the loop runs.
import * from "../../lib/Iterable.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/stream/Stream.mt";

class Log
{
    private static string text = "";

    public static function note(string entry): void { Log::text = Log::text + entry + " "; }

    public static function take(): string
    {
        string text = Log::text;
        Log::text = "";
        return text;
    }
}

// Yields 1, 2, 3; `failing` is the method that throws.
class Steps implements Iterator<Int>
{
    private string name;
    private string failing;
    private int at = 0;

    public constructor(string name, string failing)
    {
        this.name = name;
        this.failing = failing;
    }

    public function hasNext(): bool
    {
        if (this.failing == "hasNext" && this.at == 1) { throw new Exception("hasNext failed"); }
        return this.at < 3;
    }

    public function next(): Int
    {
        this.at = this.at + 1;
        if (this.failing == "next" && this.at == 2) { throw new Exception("next failed"); }
        return new Int(this.at);
    }

    public function close(): void
    {
        Log::note("close:" + this.name);
        if (this.failing == "close") { throw new Exception("close failed"); }
    }
}

class Range implements Iterable<Int>
{
    private string name;
    private string failing;

    public constructor(string name, string failing)
    {
        this.name = name;
        this.failing = failing;
    }

    public function iterator(): Iterator<Int>
    {
        if (this.failing == "iterator") { throw new Exception("iterator failed"); }
        return new Steps(this.name, this.failing);
    }

    public function toArray(): Int[] { return new Int[0]; }
}

// The iterator of a stream closes the one of its source.
class Streamed implements Iterable<Int>
{
    private Stream<Int> stream;

    public constructor(Stream<Int> stream) { this.stream = stream; }

    public function iterator(): Iterator<Int> { return this.stream.iterator(); }

    public function toArray(): Int[] { return new Int[0]; }
}

class LoggedList extends ArrayList<Int>
{
    public constructor() : super() {}

    @Override
    public function iterator(): Iterator<Int> { return new Steps("list", ""); }
}

function thrower(int n, int bad): int
{
    if (n == bad) { throw new Exception("called"); }
    return n;
}

function inBody(string failing): string
{
    try
    {
        for (Int x : new Range("a", failing))
        {
            if (x.getValue() == 2) { throw new Exception("body"); }
            Log::note("body" + x.getValue());
        }
    }
    catch (Exception e)
    {
        Log::note("catch");
        return e.getMessage();
    }
    return "none";
}

function inCallee(): string
{
    int sum = 0;
    try { for (Int x : new Range("a", "")) { sum = sum * 10 + thrower(x.getValue(), 3); } }
    catch (Exception e) { return e.getMessage() + " " + sum; }
    return "none";
}

function caughtInside(): string
{
    int seen = 0;
    for (Int x : new Range("a", ""))
    {
        try { seen = seen + thrower(x.getValue(), 2); }
        catch (Exception e) { Log::note("caught"); }
    }
    return "seen " + seen;
}

function nested(): string
{
    try
    {
        for (Int a : new Range("outer", ""))
        {
            for (Int b : new Range("middle", ""))
            {
                for (Int c : new Range("inner", "")) { thrower(a.getValue() * b.getValue() * c.getValue(), 4); }
            }
        }
    }
    catch (Exception e) { return e.getMessage(); }
    return "none";
}

function innerCloseFails(): string
{
    try
    {
        for (Int a : new Range("outer", "")) { for (Int b : new Range("inner", "close")) { thrower(b.getValue(), 2); } }
    }
    catch (Exception e) { return e.getMessage(); }
    return "none";
}

function withFinally(): string
{
    try
    {
        for (Int a : new Range("a", ""))
        {
            try { throw new Exception("tried"); }
            finally { Log::note("finally"); }
        }
    }
    catch (Exception e) { return e.getMessage(); }
    finally { Log::note("around"); }
    return "none";
}

// The loop closed the iterator already; what throws now comes from behind it.
function closedBefore(int way): string
{
    try
    {
        if (way == 0) { for (Int x : new Range("end", "close")) { } }
        if (way == 1) { for (Int x : new Range("break", "close")) { break; } }
        if (way == 2) { for (Int x : new Range("return", "close")) { return "returned"; } }
        if (way == 3) { for (Int x : new Range("end", "")) { } throw new Exception("behind end"); }
        if (way == 4) { for (Int x : new Range("break", "")) { break; } throw new Exception("behind break"); }
        if (way == 5)
        {
            for (Int a : new Range("outer", "")) { for (Int b : new Range("inner", "")) { return "" + thrower(1, 1); } }
        }
    }
    catch (Exception e) { return e.getMessage(); }
    return "none";
}

function returnInside(): int
{
    try { for (Int x : new Range("a", "")) { return x.getValue(); } }
    finally { Log::note("finally"); }
    return 0;
}

function overList(ArrayList<Int> list): string
{
    try { for (Int x : list) { thrower(x.getValue(), 1); } }
    catch (Exception e) { return e.getMessage(); }
    return "none";
}

function overStream(): string
{
    Stream<Int> stream = Streams::fromIterable<Int>(new Range("source", "")).map<Int>(x -> new Int(x.getValue() * 2));
    try { for (Int x : new Streamed(stream)) { thrower(x.getValue(), 4); } }
    catch (Exception e) { return e.getMessage(); }
    return "none";
}

function async later(int n): Promise<Int> { return new Int(n); }

function async awaiting(int bad): Promise<Int>
{
    int sum = 0;
    for (Int x : new Range("async", ""))
    {
        Int y = await later(x.getValue());
        sum = sum + thrower(y.getValue(), bad);
    }
    return new Int(sum);
}

function every(): string
{
    string all = "";
    for (string failing : ["", "iterator", "hasNext", "next", "close"]) { all = all + inBody(failing) + ": " + Log::take() + "\n"; }
    all = all + inCallee() + ": " + Log::take() + "\n";
    all = all + caughtInside() + ": " + Log::take() + "\n";
    all = all + nested() + ": " + Log::take() + "\n";
    all = all + innerCloseFails() + ": " + Log::take() + "\n";
    all = all + withFinally() + ": " + Log::take() + "\n";
    for (int way = 0; way < 6; way++) { all = all + closedBefore(way) + ": " + Log::take() + "\n"; }
    all = all + returnInside() + ": " + Log::take() + "\n";
    all = all + overList(new LoggedList()) + ": " + Log::take() + "\n";
    ArrayList<Int> plain = new ArrayList<Int>();
    plain.add(new Int(1));
    all = all + overList(plain) + ": " + Log::take() + "\n";
    all = all + overStream() + ": " + Log::take();
    return all;
}

string first = every();
print(first);
int same = 0;
for (int round = 0; round < 400; round++) { if (every() == first) { same = same + 1; } }
print(same);

for (int bad = 2; bad < 5; bad++)
{
    try { Int sum = await awaiting(bad); print("awaited " + sum.getValue() + ": " + Log::take()); }
    catch (Exception e) { print("awaited " + e.getMessage() + ": " + Log::take()); }
}

// At script scope, in a loop that is compiled while it runs.
int thrown = 0;
for (int i = 0; i < 1000; i++)
{
    try { for (Int x : new Range("s", "")) { thrower(x.getValue(), 1 + i % 4); } }
    catch (Exception e) { thrown = thrown + 1; }
    if (Log::take() != "close:s ") { print("closed otherwise in round " + i); }
}
print(thrown);

function uncaught(): void { for (Int x : new Range("u", "")) { throw new Exception("nobody"); } }
try { uncaught(); }
catch (Exception e) { print(e.getMessage() + ": " + Log::take()); }
