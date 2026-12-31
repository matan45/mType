// The type arguments of a generic call belong to the call, also after it waited
// while a call with other arguments ran.
import { Int } from "../../lib/primitives/Int.mt";
import { String } from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/Exception.mt";

class Box<T> {
    public T value;
    public constructor(T value) { this.value = value; }
    public function async <R> put(R other): Promise<Pair<T, R>> { await delay(1); return new Pair<T, R>(this.value, other); }
}
class Pair<A, B> {
    public A first;
    public B second;
    public constructor(A first, B second) { this.first = first; this.second = second; }
}

function async <T> boxed(T value, Object other): Promise<String> {
    await delay(1);
    Box<T> box = new Box<T>(value);
    Object asObject = box;
    string text = (asObject isClassOf Box<Int>) + " " + (asObject isClassOf Box<String>) + " " + (other isClassOf T);
    await delay(1);
    T[] row = new T[1];
    Object rowObject = row;
    return new String(text + " " + (rowObject isClassOf Int[]));
}

function async main(): Promise<void> {
    Promise<String> a = boxed<Int>(new Int(1), new Int(2));
    Promise<String> b = boxed<String>(new String("s"), new Int(2));
    Promise<String> c = boxed<Int>(new Int(3), new String("t"));
    print((await a).getValue());
    print((await b).getValue());
    print((await c).getValue());
    Promise<Pair<Int, String>> p = new Box<Int>(new Int(4)).put<String>(new String("x"));
    Promise<Pair<String, Int>> q = new Box<String>(new String("y")).put<Int>(new Int(5));
    Object first = await p;
    Object second = await q;
    print((first isClassOf Pair<Int, String>) + " " + (second isClassOf Pair<String, Int>) + " " + (second isClassOf Pair<Int, String>));
}

main();
