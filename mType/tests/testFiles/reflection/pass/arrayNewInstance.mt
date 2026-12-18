// MYT-557: Array::newInstance makes a one-dimensional array of a component
// Class: a primitive, a box class, a class, an interface, a value class, a
// closed generic, a functional interface, or a component read from another
// array's Class. Its getClass() is Class::forName(component + "[]") (AC4);
// elements start as the type's default; the result casts back to the typed
// array and works with compiled code at sizes 4, 16 and 40. A
// multi-dimensional component, void and a negative length are rejected.
import * from "../../lib/reflect/Array.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Shape {
    function area(): int;
}

interface IntOp {
    function apply(int x): int;
}

class Animal {
    public string name;

    public constructor(string name) {
        this.name = name;
    }
}

value class Vec {
    public int x;

    public constructor(int x) {
        this.x = x;
    }
}

class Box<T> {
    public T? item;

    public constructor() {
        this.item = null;
    }
}

function describe(string component, int length): void {
    Class c = Class::forName(component);
    Object made = Array::newInstance(c, length);
    Class madeClass = made.getClass();
    print(component + ": " + madeClass.getName() + " length=" + Array::getLength(made) +
          " AC4=" + (madeClass == Class::forName(c.getName() + "[]")) +
          " component=" + (madeClass.getComponentType() == c));
}

string[] components = ["int", "float", "bool", "string", "Int", "Animal", "Shape", "Vec", "Box<Int>", "IntOp"];
for (string component : components) {
    describe(component, 3);
}

Object ints = Array::newInstance(Class::forName("int"), 2);
Object strings = Array::newInstance(Class::forName("string"), 2);
Object animals = Array::newInstance(Class::forName("Animal"), 2);
print("defaults: " + Array::get(ints, 0) + " [" + Array::get(strings, 1) + "] " +
      (((Animal[]) animals)[0] == null));

int[] sizes = [4, 16, 40];
for (int size : sizes) {
    int[] typed = (int[]) Array::newInstance(Class::forName("int"), size);
    for (int i = 0; i < size; i = i + 1) {
        typed[i] = i * 2;
    }
    Animal[] herd = (Animal[]) Array::newInstance(Class::forName("Animal"), size);
    for (int i = 0; i < size; i = i + 1) {
        herd[i] = new Animal("a" + i);
    }
    Object last = herd[size - 1];
    print("size " + size + ": last int=" + typed[size - 1] + " via get=" + Array::get(typed, size - 1) +
          " animal=" + herd[size - 1].name + " isClassOf=" + (last isClassOf Animal));
}

Class intArray = Class::forName("int[]");
Class? component = intArray.getComponentType();
if (component != null) {
    print("from getComponentType: " + Array::newInstance(component, 1).getClass().getName());
}

try {
    Array::newInstance(intArray, 2);
} catch (UnsupportedOperationException e) {
    print("multi-dimensional: " + e.getMessage());
}
try {
    Array::newInstance(Class::forName("void"), 2);
} catch (IllegalArgumentException e) {
    print("void: " + e.getMessage());
}
try {
    Array::newInstance(Class::forName("int"), -1);
} catch (IllegalArgumentException e) {
    print("negative: " + e.getMessage());
}

// Expected output:
// int: int[] length=3 AC4=true component=true
// float: float[] length=3 AC4=true component=true
// bool: bool[] length=3 AC4=true component=true
// string: string[] length=3 AC4=true component=true
// Int: Int[] length=3 AC4=true component=true
// Animal: Animal[] length=3 AC4=true component=true
// Shape: Shape[] length=3 AC4=true component=true
// Vec: Vec[] length=3 AC4=true component=true
// Box<Int>: Box<Int>[] length=3 AC4=true component=true
// IntOp: IntOp[] length=3 AC4=true component=true
// defaults: 0 [] true
// size 4: last int=6 via get=6 animal=a3 isClassOf=true
// size 16: last int=30 via get=30 animal=a15 isClassOf=true
// size 40: last int=78 via get=78 animal=a39 isClassOf=true
// from getComponentType: int[]
// multi-dimensional: Array.newInstance: multi-dimensional arrays are not supported (component type int[])
// void: Array.newInstance: cannot create an array of void
// negative: Array size cannot be negative: -1
