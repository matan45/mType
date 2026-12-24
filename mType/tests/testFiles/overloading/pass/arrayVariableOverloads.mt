// An array fits a parameter of its own array type or of a type parameter's; a
// Dog[] is no Pet[], so an overload with a Pet[] is not chosen for it. It was,
// and the check of the argument then refused the call.
import * from "../../lib/primitives/Int.mt";

class Pet { public constructor() { } }
class Dog extends Pet { public constructor() : super() { } }

function kind(Pet[] pets): string { return "Pet[]"; }
function <T> kind(T[] values): string { return "T[] " + values.length; }
function other(Pet[] pets): string { return "Pet[]"; }
function other(Object value): string { return "Object"; }
function count(int[] numbers): string { return "int[] " + numbers.length; }
function count(string text): string { return "string"; }
class Pick {
    public constructor() { }
    public function kind(Object[] values): string { return "Object[]"; }
    public function <T> kind(T[] values): string { return "T[] " + values.length; }
    public function number(int[] values): string { return "int[]"; }
    public function number(Int[] values): string { return "Int[]"; }
    public function grid(Dog[][] rows): string { return "Dog[][]"; }
    public function grid(Dog[] row): string { return "Dog[]"; }
    public static function of(Pet[] pets): string { return "Pet[]"; }
    public static function of(Object value): string { return "Object"; }
}
class Shelf<T> {
    public constructor() { }
    public function put(T[] values): string { return "T[]"; }
    public function put(int count): string { return "int"; }
    public function through(T[] values): string { return this.put(values) + " " + this.put(1); }
}

Dog[] dogs = [new Dog(), new Dog()];
Pet[] pets = [new Dog()];
Object[] things = [new Dog(), new Pet()];
print(kind(dogs) + ", " + kind(pets));
print(other(dogs) + ", " + other(pets));
Pick pick = new Pick();
int[] numbers = [1];
Int[] boxes = [new Int(1)];
print(pick.kind<Dog>(dogs) + ", " + pick.kind(things));
print(pick.number(numbers) + ", " + pick.number(boxes));
print(pick.grid(new Dog[2][2]) + ", " + pick.grid(dogs));
print(Pick::of(dogs) + ", " + Pick::of(pets));
print(new Shelf<Dog>().through(dogs));
print(count(numbers) + ", " + count("a") + ", " + count(new int[3]));

// Expected output:
// T[] 2, Pet[]
// Object, Pet[]
// T[] 2, Object[]
// int[], Int[]
// Dog[][], Dog[]
// Object, Pet[]
// T[] int
// int[] 1, string, int[] 3
