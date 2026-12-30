// MYT-752 (2): a lambda passed for a `Fn<T, T>` whose T the call binds has the
// types of that Fn, also when the code around the call has a T of its own.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Fn<A, B> { function apply(A value): B; }
interface Act<A> { function run(A value): void; }

class My<T> {
    public T value;

    public constructor(T value) { this.value = value; }

    public function each(Act<T> action): void { action.run(this.value); }
    public function map(Fn<T, T> change): T { return change.apply(this.value); }
    public function isFnOfInts(Fn<T, T> change): bool { Object o = change; return o isClassOf Fn<Int, Int>; }
}

class Runner<T> {
    public constructor() { }

    public function run(My<Int> number, My<T> own): void {
        number.each(x -> { Int y = x; print(y + 1); });
        own.each(x -> { T y = x; print(y); });
    }
}

function <T> isFnOfInts(Fn<T, T> change): bool { Object o = change; return o isClassOf Fn<Int, Int>; }

function <T> run(My<T> own, My<Int> number): void {
    number.each(x -> { Int y = x; print(y); });
    own.each(x -> { T y = x; print(y); });
    print(number.map(x -> x + 1));
    print(isFnOfInts<T>(x -> x) + " " + isFnOfInts<Int>(x -> x));
    print(own.isFnOfInts(x -> x) + " " + number.isFnOfInts(x -> x));
}

run<String>(new My<String>("s"), new My<Int>(4));
run<Int>(new My<Int>(7), new My<Int>(8));
new Runner<String>().run(new My<Int>(4), new My<String>("t"));
