// A lambda that waits sees what the function around it, or another lambda, did
// to a captured variable meanwhile; the variable lives on when that function
// has returned.
import { Int } from "../../lib/primitives/Int.mt";

interface Reader { function async read(): Promise<Int>; }
interface Adder { function async add(int n): Promise<Int>; }

class Pair {
    public Adder adder;
    public Reader reader;
    public constructor(Adder adder, Reader reader) { this.adder = adder; this.reader = reader; }
}

function make(int start): Pair {
    int count = start;
    Adder adder = async n -> { int before = count; await delay(1); count = count + n; return before * 1000 + count; };
    Reader reader = async () -> { await delay(40); return count; };
    count = count + 1;
    return new Pair(adder, reader);
}

function async main(): Promise<void> {
    int n = 1;
    Reader late = async () -> { int before = n; await delay(2); return before * 100 + n; };
    Promise<Int> pending = late.read();
    n = 2;
    print((await pending).getValue());

    Pair one = make(5);
    Pair two = make(50);
    Promise<Int> read = one.reader.read();
    Promise<Int> a = one.adder.add(10);
    Promise<Int> b = one.adder.add(200);
    Promise<Int> c = two.adder.add(1);
    print((await a).getValue() + " " + (await b).getValue() + " " + (await c).getValue());
    print((await read).getValue() + " " + (await two.reader.read()).getValue());
}

main();
