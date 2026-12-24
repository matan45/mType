// MYT-738: the methods a for-each calls on an iterator of the script. close()
// runs like any other method: it reads and writes `this` and has locals, and
// what it throws reaches the script (compiled code used to drop it). An
// exception of iterator(), hasNext(), next() or close() ends the loop there.
import * from "../../lib/Iterable.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Int.mt";

class Log {
    public static string text = "";
    public static int bodies = 0;
    public static int openCount = 0;
}

class Steps implements Iterator<Int> {
    private int at = 0;
    private int size;
    private string failing;
    public constructor(int size, string failing) {
        this.size = size;
        this.failing = failing;
        Log::openCount = Log::openCount + 1;
    }
    private function step(string place): void {
        if (this.failing == place && (place == "close" || this.at == 2)) { throw new Exception(place + " failed"); }
    }
    public function hasNext(): bool {
        this.step("hasNext");
        return this.at < this.size;
    }
    public function next(): Int {
        this.at = this.at + 1;
        this.step("next");
        return new Int(this.at);
    }
    public function close(): void {
        int before = Log::openCount;
        int after = before - 1;
        Log::openCount = after;
        Log::text = Log::text + "[closed at " + this.at + "]";
        this.step("close");
    }
}

class Range implements Iterable<Int> {
    private int size;
    private string failing;
    public constructor(int size, string failing) { this.size = size; this.failing = failing; }
    public function iterator(): Iterator<Int> {
        if (this.failing == "iterator") { throw new Exception("iterator failed"); }
        return new Steps(this.size, this.failing);
    }
    public function toArray(): Int[] { return new Int[0]; }
}

// The same through a list whose class has its own iterator().
class Numbers extends ArrayList<Int> {
    public static string failing = "";
    public constructor() : super() {}
    @Override
    public function iterator(): Iterator<Int> { return new Steps(5, Numbers::failing); }
}

function sum(Range range): int {
    int sum = 0;
    for (Int x : range) {
        Log::bodies = Log::bodies + 1;
        sum = sum + x.getValue();
    }
    Log::text = Log::text + " after";
    return sum;
}

function sumOfList(ArrayList<Int> list): int {
    int sum = 0;
    for (Int x : list) {
        Log::bodies = Log::bodies + 1;
        sum = sum + x.getValue();
    }
    Log::text = Log::text + " after";
    return sum;
}

function upTo(Range range, int last): int {
    int sum = 0;
    for (Int x : range) {
        if (x.getValue() % 2 == 0) { continue; }
        sum = sum * 10 + x.getValue();
        if (x.getValue() >= last) { break; }
    }
    return sum;
}

function nested(int n): int {
    int count = 0;
    for (Int x : new Range(n, "")) {
        for (Int y : new Range(x.getValue(), "")) { count++; }
    }
    return count;
}

function report(string name, string result): void {
    print(name + ": " + result + ", bodies " + Log::bodies + "," + Log::text);
    Log::text = "";
    Log::bodies = 0;
}

string[] places = ["none", "iterator", "hasNext", "next", "close"];
for (string place : places) {
    for (int round = 0; round < 3; round++) {
        string result = "";
        try { result = "" + sum(new Range(5, place)); }
        catch (Exception e) { result = e.getMessage(); }
        if (round != 1) { report(place, result); }
        else { Log::text = ""; Log::bodies = 0; }

        if (place != "iterator") {
            Numbers::failing = place;
            try { result = "" + sumOfList(new Numbers()); }
            catch (Exception e) { result = e.getMessage(); }
            if (round != 1) { report("list " + place, result); }
            else { Log::text = ""; Log::bodies = 0; }
        }
    }
}

for (int round = 0; round < 3; round++) { print(upTo(new Range(9, ""), 5)); }
report("break", "done");
Log::openCount = 0;
print(nested(3) + " " + Log::openCount);

// Many loops in one call: each leaves the operand stack as it found it.
function many(int rounds): int {
    int total = 0;
    for (int i = 0; i < rounds; i++) {
        for (Int x : new Range(2, "")) { total = total + x.getValue(); }
        Log::text = "";
    }
    return total;
}
print(many(3000) + " " + Log::openCount);
