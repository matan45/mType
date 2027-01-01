import * from "../../lib/primitives/Int.mt";

function async one(): Promise<Int> {
    return new Int(1);                       // async wraps the value
}

function same(): Promise<Int> {
    return one();                            // not async: hands on the promise itself
    // return new Int(1);                    // compile error: nothing wraps it here
}

Promise<Int> p = same();
Int n = await p;
print(n.getValue());

Object o = p;
print(o isClassOf Promise);
print(o);
print(p == (Promise<Int>) o);
