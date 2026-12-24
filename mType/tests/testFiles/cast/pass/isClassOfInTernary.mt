// `x isClassOf Q ? a : b` is a conditional. The `?` used to be read as part of
// the type, so the script did not parse.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Animal {
    public constructor() { }
    public function name(): string { return "animal"; }
}
class Dog extends Animal {
    public constructor() : super() { }
    @Override
    public function name(): string { return "dog"; }
    public function bark(): string { return "woof"; }
}
class Box<T> {
    public T item;
    public constructor(T item) { this.item = item; }
}
class Pair<K, V> { public constructor() { } }

function <T> describe(Object o, T other): string {
    return o isClassOf T ? "a T" : o isClassOf Box<T> ? "a box of T" : "other";
}
function minus(Object o): int { return o isClassOf Dog ? -1 : 1; }
function bits(Object o): int { return o isClassOf Dog ? ~2 : 3; }
function step(Object o, int n): int { return o isClassOf Dog ? ++n : --n; }
function row(Object o): int[] { return o isClassOf Dog ? [1, 2] : [3]; }
function group(Object o): int { return o isClassOf Dog ? (1 + 2) * 2 : (4); }
function flip(Object o, bool on): bool { return o isClassOf Dog ? !on : on; }
function made(Object o): Animal { return o isClassOf Dog ? new Dog() : new Animal(); }
function text(Object o): string { return o isClassOf Dog ? $"dog {1 + 1}" : "none"; }

Animal dog = new Dog();
Object number = new Int(5);

print(dog isClassOf Dog ? "dog" : "no dog");
print(number isClassOf Dog ? "dog" : "no dog");
print(dog isClassOf Dog ? ((Dog) dog).bark() : dog.name());
print(minus(dog) + " " + minus(number));
print(bits(dog) + " " + bits(number));
print(step(dog, 5) + " " + step(number, 5));
print(row(dog).length + " " + row(number).length);
print(group(dog) + " " + group(number));
print(flip(dog, true) + " " + flip(number, true));
print(made(dog).name() + " " + made(number).name());
print(text(dog) + " " + text(number));

// Generic types, arrays and nested conditionals.
Object boxed = new Box<Int>(new Int(1));
Object numbers = [1, 2, 3];
print(boxed isClassOf Box<Int> ? "Box<Int>" : "other");
print(boxed isClassOf Box<String> ? "Box<String>" : "other");
print(numbers isClassOf int[] ? "int[]" : "other");
print(describe(number, new Int(0)) + ", " + describe(boxed, new Int(0)) + ", " + describe(dog, new Int(0)));
print(number isClassOf Dog ? "dog" : number isClassOf Int ? "int" : "other");
print(dog isClassOf Dog && number isClassOf Int ? "both" : "not both");
print((dog isClassOf Dog ? 1 : 2) + (number isClassOf Dog ? 10 : 20));

// The `?` still belongs to the type where no operand follows it.
bool maybe = dog isClassOf Dog?;
print(maybe);
if (dog isClassOf Dog?) { print("Dog?"); }
print(dog isClassOf Dog? ? "nullable" : "other");
Object pair = new Pair<Dog?, Int>();
print(pair isClassOf Pair<Dog?, Int> ? "Pair<Dog?, Int>" : "other");

int hits = 0;
for (int i = 0; i < 3000; i++) {
    Object o = i % 3 == 0 ? dog : number;
    hits = hits + (o isClassOf Dog ? 1 : 0);
}
print(hits);
