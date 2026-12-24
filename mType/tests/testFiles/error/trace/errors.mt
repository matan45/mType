// MYT-743: errors that the run time raises in compiled code, in a function and
// in a loop that was compiled while it ran.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/RuntimeException.mt";
import * from "../../lib/exceptions/ClassCastException.mt";
import * from "../../lib/exceptions/IndexOutOfBoundsException.mt";
import * from "../../lib/exceptions/NullPointerException.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Animal {
    public int age;
    public constructor(int age) { this.age = age; }
    public function speak(int n): int { return this.age + n; }
}
class Dog extends Animal {
    public constructor(int age) : super(age) {}
}
class Cat extends Animal {
    public constructor(int age) : super(age) {}
}

class Raise {
    public static function read(int[] cells, int n): int { return cells[n]; }
    public static function store(int[] cells, int n): int { cells[n] = n; return n; }
    public static function call(Animal[] animals, int n): int { return animals[n].speak(n); }
    public static function get(Animal[] animals, int n): int { return animals[n].age; }
    public static function set(Animal[] animals, int n): int { animals[n].age = n; return n; }
    public static function cast(Animal animal): int { Dog dog = (Dog) animal; return dog.age; }
    public static function text(string text, int n): string { return new String(text).substring(n, 1).getValue(); }
    public static function matrix(int[][] rows, int n): int { return rows[1][n]; }
}

int[] cells = new int[3];
int[][] rows = new int[2][3];
Animal[] animals = new Animal[4];
for (int i = 0; i < 3; i++) { animals[i] = new Dog(i); }

function run(int kind, int n): string {
    if (kind == 0) { return "" + Raise::read(cells, n); }
    if (kind == 1) { return "" + Raise::store(cells, n); }
    if (kind == 2) { return "" + Raise::matrix(rows, n); }
    if (kind == 3) { return "" + Raise::call(animals, n); }
    if (kind == 4) { return "" + Raise::get(animals, n); }
    if (kind == 5) { return "" + Raise::set(animals, n); }
    if (kind == 6) { Animal animal = n < 3 ? animals[0] : new Cat(1); return "" + Raise::cast(animal); }
    if (kind == 7) { return Raise::text("abc", n); }
    return "";
}

for (int kind = 0; kind < 8; kind++) {
    for (int i = 0; i < 20; i++) {
        int n = i < 19 ? i % 3 : 3;
        try {
            string result = run(kind, n);
            if (i > 16) { print(result); }
        } catch (Exception e) {
            print(e.getMessage());
            print(e.getStackTrace());
        }
    }
}
