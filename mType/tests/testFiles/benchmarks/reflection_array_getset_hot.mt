// MYT-557: reflective array access in a hot loop: Array::set on an int[64]
// and an Animal[64] made by Array::newInstance (an element conversion, the
// compiled store's checks, a bounds check per call), Array::get on the
// Animal[64] and Array::getLength. Medians are recorded in docs/bench-baseline.md.
// TARGET: ~1-5s JIT-on and --no-jit.
// Path: __reflect_arraySet / __reflect_arrayGet / __reflect_arrayGetLength
// (core/ArrayAccessor), InvocationBinder::convert, NativeArrayAccess::checkStore.
import * from "../lib/primitives/Int.mt";
import * from "../lib/reflect/Array.mt";

class Animal {
    public int legs;

    public constructor(int legs) {
        this.legs = legs;
    }
}

int ROUNDS = 400000;
int SIZE = 64;
Object ints = Array::newInstance(Class::forName("int"), SIZE);
Object herd = Array::newInstance(Class::forName("Animal"), SIZE);
Animal[] animals = new Animal[4];
for (int i = 0; i < 4; i = i + 1) {
    animals[i] = new Animal(i);
}
Object[] values = new Object[SIZE];
for (int i = 0; i < SIZE; i = i + 1) {
    values[i] = new Int(i);
}

int total = 0;
int legs = 0;
for (int round = 0; round < ROUNDS; round = round + 1) {
    int slot = round % SIZE;
    Array::set(ints, slot, values[slot]);
    Array::set(herd, slot, animals[round % 4]);
    total = total + Array::getLength(ints) + slot;
    Animal animal = (Animal) Array::get(herd, slot);
    legs = legs + animal.legs;
}

int[] typed = (int[]) ints;
print("reflection_array_getset_hot rounds=" + ROUNDS + " total=" + total + " legs=" + legs +
      " last=" + typed[(ROUNDS - 1) % SIZE]);
