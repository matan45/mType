// A type parameter of the code a call is in is a type of its own: put(T) of a
// Pot<T> takes a T exactly, and beats put(Object).
import * from "../../lib/primitives/Int.mt";

class Pot<T> {
    public string made;
    public constructor(T first) { this.made = "constructor T"; }
    public constructor(Object first) { this.made = "constructor Object"; }

    public function put(T value): string { return "put T"; }
    public function put(Object value): string { return "put Object"; }

    // The class's own T.
    public function again(T value): string { return this.put(value) + ", " + put(value); }
    public function copy(T value): string { return new Pot<T>(value).made; }
    // Null fits a T that may stand for Int?.
    public function none(): string { return this.take(null); }
    public function take(T value): string { return "take T"; }
    public function take(int value): string { return "take int"; }

    // A type parameter of the method, with the name of the caller's.
    public function <U> either(U value): string { return "either U"; }
    public function <U> either(Pot<U> value): string { return "either Pot<U>"; }
}

class Sub<V> extends Pot<V> {
    public constructor(V first) : super(first) { }
    public function twice(V value): string { return put(value) + ", " + super.put(value); }
}

function <T> into(Pot<T> pot, T value): string {
    return pot.put(value) + ", " + new Pot<T>(value).made;
}

function <U> inferred(Pot<Int> pot, U value, Pot<U> other): string {
    return pot.either<U>(value) + ", " + pot.either<U>(other);
}

Pot<Int> pot = new Pot<Int>(new Int(1));
print(pot.made);
print(pot.put(new Int(1)));
print(pot.put(pot));
print(pot.again(new Int(1)));
print(pot.copy(new Int(1)));
print(pot.none());
print(into<Int>(pot, new Int(1)));
print(new Sub<Int>(new Int(1)).twice(new Int(2)));
print(new Sub<Int>(new Int(1)).made);
print(inferred<Int>(pot, new Int(1), pot));
