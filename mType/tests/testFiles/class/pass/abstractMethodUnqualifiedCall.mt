// A call of an abstract method without "this." is a call like any other: its
// arguments are converted to the parameter types (int to float, a primitive to
// its box), a lambda has the type of its parameter, and the overload is the one
// that fits the arguments. It passed the arguments as they were, and overloads
// were chosen by their number alone.
import * from "../../lib/primitives/Int.mt";

interface Num { function run(int n): int; }
interface Sup { function get(): int; }
class Pet { public constructor() { } }
class Dog extends Pet { public constructor() : super() { } }

abstract class Shelf {
    public constructor() { }
    public abstract function half(float x): string;
    public abstract function half(float x, int y): string;
    public abstract function boxed(Int n): int;
    public abstract function plain(int n): int;
    public abstract function kind(int x): string;
    public abstract function kind(string x): string;
    public abstract function kind(float x): string;
    public abstract function pet(Pet x): string;
    public abstract function pet(Dog x): string;
    public abstract function lend(Sup f): int;
    public abstract function lend(Num f): int;
    public abstract function all(Pet[] pets): int;

    public function halves(): string { return half(3) + " " + half(3, 4) + " " + this.half(3); }
    public function boxes(): int { return boxed(4) + plain(new Int(5)); }
    public function kinds(): string { return kind(1) + " " + kind("a") + " " + kind(1.5); }
    public function pets(): string { return pet(new Dog()) + " " + pet(new Pet()) + " " + this.pet(new Dog()); }
    public function lends(): int { return lend(x -> x + 1) + lend(() -> 10); }
    public function count(): int { return all([]) + all([new Dog(), new Pet()]); }
}

// Without a body of its own: it calls the abstract methods it inherits.
abstract class Middle extends Shelf {
    public constructor() : super() { }
    public function inherited(): string {
        return half(5) + " " + kind(2) + " " + kind("b") + " " + pet(new Dog()) + " " + lend(() -> 7);
    }
}

class Oak extends Middle {
    public constructor() : super() { }
    @Override public function half(float x): string { return "" + (x / 2); }
    @Override public function half(float x, int y): string { return "" + (x / 2 + y); }
    @Override public function boxed(Int n): int { return n.getValue(); }
    @Override public function plain(int n): int { return n * 10; }
    @Override public function kind(int x): string { return "int" + (x + 1); }
    @Override public function kind(string x): string { return "string" + x; }
    @Override public function kind(float x): string { return "float" + (x / 2); }
    @Override public function pet(Pet x): string { return "Pet"; }
    @Override public function pet(Dog x): string { return "Dog"; }
    @Override public function lend(Sup f): int { return f.get(); }
    @Override public function lend(Num f): int { return f.run(5); }
    @Override public function all(Pet[] pets): int { return pets.length; }
}

Oak oak = new Oak();
for (int i = 0; i < 3; i++) {
    print(oak.halves());
    print(oak.boxes());
    print(oak.kinds());
    print(oak.pets());
    print(oak.lends());
    print(oak.count());
    print(oak.inherited());
}
Middle middle = oak;
print(middle.half(7) + " " + middle.kind(3) + " " + middle.kind("c") + " " + middle.pet(new Dog()) + " " + middle.boxed(6));

// Expected output:
// 1.5 5.5 1.5
// 54
// int2 stringa float0.75
// Dog Pet Dog
// 16
// 2
// 2.5 int3 stringb Dog 7
// 1.5 5.5 1.5
// 54
// int2 stringa float0.75
// Dog Pet Dog
// 16
// 2
// 2.5 int3 stringb Dog 7
// 1.5 5.5 1.5
// 54
// int2 stringa float0.75
// Dog Pet Dog
// 16
// 2
// 2.5 int3 stringb Dog 7
// 3.5 int4 stringc Dog 6
