// MYT-602 (1): array arguments that fit keep compiling: the exact element
// type, a primitive array, an array literal of `new` elements for a
// supertype parameter (MYT-137 target-typed literal), a `T[]` parameter of
// a generic function, a T[] to T[][]-shaped parameter, an array passed
// to a plain Object parameter (MYT-281), and a `U[]` whose element is a type
// parameter (lenient, like a MYT-600 generic argument).

class Animal {
    public constructor() {}
}

class Dog extends Animal {
    public constructor() : super() {}
}

function countAnimals(Animal[] a): int { return a.length; }
function sumInts(int[] xs): int {
    int s = 0;
    for (int i = 0; i < xs.length; i = i + 1) { s = s + xs[i]; }
    return s;
}
function <T> firstOf(T[] xs): T { return xs[0]; }
function <T> rows(T[] xs): int { return xs.length; }
function anything(Object o): bool { return o != null; }
function sizeOf(Object[] xs): int { return xs.length; }
function <U> countAll(U[] xs): int { return sizeOf(xs); }

class Sink {
    public constructor() {}
    public function take(Animal[] a): int { return a.length; }
}

Animal[] animals = new Animal[2];
int[] nums = [1, 2, 3];
Dog[] dogs = new Dog[1];
dogs[0] = new Dog();
Dog[][] grid = new Dog[3][1];

print(countAnimals(animals));
print(sumInts(nums));
print(countAnimals([new Dog(), new Dog(), new Dog()]));
print(firstOf<Dog>(dogs) isClassOf Dog);
print(rows<Dog[]>(grid));
print(anything(nums));
print(new Sink().take(animals));
Object[] objects = new Object[4];
print(countAll<Object>(objects));

// Expected output:
// 2
// 6
// 3
// true
// 3
// true
// 2
// 4
