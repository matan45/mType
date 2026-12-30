import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/exceptions/ClassCastException.mt";
// MYT-752: the same in compiled code: a loop, a function and a method that run
// often, with an int, an Int, and once a value that is neither.

interface Service { function <A, B> convert(A item, Function<A, B> how): B; }
class Converts implements Service {
    public constructor() { }
    public function <A, B> convert(A item, Function<A, B> how): B { return how.apply(item); }
}
Service service = new Converts();
class Dog { public constructor() { } }
Dog dog = new Dog();
string[] names = ["a", "b", "c", "d"];

function pick(int i): int { return service.convert(new Int(i % 4), x -> x); }
function raw(int i): int { return service.convert(i % 4, x -> x + 0); }
function same(int i): bool { return service.convert(new Int(i), x -> x) == i; }
function wrong(int i): int {
    return service.convert(i, x -> { if (x == 1500) { return dog; } return x; });
}
class Sums {
    private int sum = 0;
    private float part = 0.0;
    public constructor() { }
    public function add(int i): void {
        this.sum += service.convert(new Int(i), x -> x);
        this.part = service.convert(new Float(0.5), x -> x);
        if (service.convert(new Bool(i % 2 == 0), x -> x)) { this.sum += 1; }
        switch (service.convert(new Int(i % 3), x -> x)) { case 1: this.sum += 10; break; default: this.sum += 2; }
    }
    public function result(): string { return "" + this.sum + " " + this.part; }
}

int b = 0;
int equal = 0;
int wrongs = 0;
Sums sums = new Sums();
for (int i = 0; i < 3000; i++) {
    if (names[pick(i)] == "b") { b++; }
    if (names[raw(i)] == "b") { b++; }
    if (same(i)) { equal++; }
    sums.add(i);
    int index = service.convert(new Int(i % 4), x -> x);
    if (names[index] == "c") { b++; }
    try {
        wrongs += wrong(i) == i ? 0 : 1;
    } catch (ClassCastException e) {
        print(i);
        print(e.getMessage());
    }
}
print(b);
print(equal);
print(wrongs);
print(sums.result());
int last = 0;
try {
    for (int i = 0; i < 3000; i++) {
        last = i;
        int value = service.convert(i, x -> { if (x == 2500) { return dog; } return x; });
    }
} catch (ClassCastException e) {
    print(last);
    print(e.getMessage());
}
