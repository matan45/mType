// MYT-557: reflective array access in a hot loop (past OSR in the JIT tier):
// Array::set into an int[40] and an Animal[40] made by Array::newInstance,
// compiled reads of what it stored, and a caught out-of-range read at the
// end. The total matches in both tiers.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Array.mt";

class Animal {
    public string name;

    public constructor(string name) {
        this.name = name;
    }
}

class Dog extends Animal {
    public constructor(string name) : super(name) { }
}

function run(int rounds): int {
    int[] ints = (int[]) Array::newInstance(Class::forName("int"), 40);
    Animal[] herd = (Animal[]) Array::newInstance(Class::forName("Animal"), 40);
    Object[] boxed = new Object[1];
    int total = 0;
    for (int i = 0; i < rounds; i = i + 1) {
        boxed[0] = new Int(i);
        Array::set(ints, i % 40, boxed[0]);
        Array::set(herd, i % 40, new Dog("d"));
        total = total + ints[i % 40] + Array::getLength(herd) - 40;
    }
    int caught = 0;
    try {
        Array::get(ints, 40);
    } catch (IndexOutOfBoundsException e) {
        caught = 1;
    }
    return total + caught;
}

print("total: " + run(5000));

// Expected output:
// total: 12497501
