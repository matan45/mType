// A for-each whose body waits keeps its iterator; two loops over one list, each
// in its own call, do not disturb each other. An exception from the await
// closes the iterator before the catch runs.
import * from "../../lib/Iterable.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/exceptions/Exception.mt";
import { Int } from "../../lib/primitives/Int.mt";

// Waits that end one after the other: who waits for the same one goes on in the
// order of waiting, however long the machine takes in between.
class Rounds {
    public Promise<void>[] all;
    public constructor(int count) {
        this.all = new Promise<void>[count];
        this.all[0] = delay(5);
        for (int i = 1; i < count; i++) { this.all[i] = Rounds::after(this.all[i - 1]); }
    }
    private static function async after(Promise<void> before): Promise<void> { await before; await delay(1); }
}

class Trace {
    public static string text = "";
    public static function note(string entry): void { Trace::text = Trace::text + entry + " "; }
}

class Steps implements Iterator<Int> {
    private string name;
    private int at = 0;
    public constructor(string name) { this.name = name; }
    public function hasNext(): bool { return this.at < 3; }
    public function next(): Int { this.at = this.at + 1; return new Int(this.at); }
    public function close(): void { Trace::note("close:" + this.name); }
}

class Range implements Iterable<Int> {
    private string name;
    public constructor(string name) { this.name = name; }
    public function iterator(): Iterator<Int> { return new Steps(this.name); }
    public function toArray(): Int[] { return new Int[0]; }
}

function async walk(Rounds rounds, string name, ArrayList<Int> list): Promise<Int> {
    int sum = 0;
    for (Int x : list) {
        Trace::note(name + x.getValue());
        await rounds.all[x.getValue() - 1];
        sum = sum * 10 + x.getValue();
    }
    return sum;
}

function async failing(string name, int bad): Promise<Int> {
    int sum = 0;
    try {
        for (Int x : new Range(name)) {
            if (x.getValue() == bad) { await delayReject(1, new Exception("round " + bad)); } else { await delay(1); }
            sum = sum + x.getValue();
        }
    } catch (Exception e) {
        Trace::note("catch:" + e.getMessage());
        return -sum;
    }
    return sum;
}

function async main(): Promise<void> {
    ArrayList<Int> list = new ArrayList<Int>();
    for (int i = 1; i <= 3; i++) { list.add(new Int(i)); }
    Rounds rounds = new Rounds(3);
    Promise<Int> a = walk(rounds, "a", list);
    Promise<Int> b = walk(rounds, "b", list);
    print((await a).getValue() + " " + (await b).getValue() + " | " + Trace::text);
    Trace::text = "";
    Promise<Int> c = failing("c", 2);
    Promise<Int> d = failing("d", 9);
    print((await c).getValue() + " " + (await d).getValue() + " | " + Trace::text);
}

main();
