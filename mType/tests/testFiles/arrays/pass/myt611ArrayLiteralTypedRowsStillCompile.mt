// MYT-611: the element check of an array literal rejects only what provably
// does not fit. Row variables, int rows of a float[][], subclass instances,
// raw ints in an Int[], mixed objects in an Object[] and elements typed by a
// type parameter all still compile.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
class Animal { public constructor() {} public function name(): string { return "animal"; } }
class Dog extends Animal { public constructor() {} public function name(): string { return "dog"; } }
class Cat extends Animal { public constructor() {} public function name(): string { return "cat"; } }
class Thing { public constructor() {} }

function <T> pair(T a, T b): T[] {
    T[] r = [a, b];
    return r;
}

function total(int[][] g): int {
    int t = 0;
    for (int i = 0; i < g.length; i = i + 1) {
        for (int j = 0; j < g[i].length; j = j + 1) { t = t + g[i][j]; }
    }
    return t;
}

int[] row = [1, 2];
int[][] g = [row, [3]];
print(total(g));
print(total([[4, 5], row]));

float[][] f = [[1, 2.5], [3]];
print(f[0][1] + f[1][0]);

Animal[] pets = [new Dog(), new Cat()];
print(pets[1].name());

Int[] boxes = [1, 2];
print(boxes.length);

Object[] mixed = [new Dog(), new Thing()];
print(mixed.length);

Dog[] dogs = pair<Dog>(new Dog(), new Dog());
print(dogs[1].name());

// Expected output:
// 6
// 12
// 5.5
// cat
// 2
// 2
// dog
