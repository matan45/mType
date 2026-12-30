// MYT-547: getClass() on an array returns its array Class (isArray(), the
// same mirror Class.forName gives), for every array shape: primitive and
// object elements, a rectangular int[][], an object array of 16+ elements
// (stored as columns, MYT-378) and an Object[]; the static type of the
// receiver does not matter (the array typed as Object).
import * from "../../lib/reflect/Class.mt";

class Animal {
    public string name;

    public constructor(string name) {
        this.name = name;
    }
}

int[] ints = new int[3];
Class intsClass = ints.getClass();
print("int[]: " + intsClass.getName() + " isArray=" + intsClass.isArray() +
      " same=" + (intsClass == Class::forName("int[]")));
Class? component = intsClass.getComponentType();
if (component != null) {
    print("component: " + component.getName());
}

Animal[] pair = new Animal[2];
print("Animal[]: " + pair.getClass().getName() + " same=" + (pair.getClass() == Class::forName("Animal[]")));

Animal[] herd = new Animal[20];
for (int i = 0; i < 20; i = i + 1) {
    herd[i] = new Animal("a" + i);
}
print("Animal[20]: " + herd.getClass().getName() + " same as small=" + (herd.getClass() == pair.getClass()));

int[][] grid = new int[2][3];
print("int[][]: " + grid.getClass().getName() + " isArray=" + grid.getClass().isArray());

Object[] things = new Object[2];
print("Object[]: " + things.getClass().getName());

Object asObject = ints;
print("typed Object: " + asObject.getClass().getName() + " same=" + (asObject.getClass() == intsClass));

// Expected output:
// int[]: int[] isArray=true same=true
// component: int
// Animal[]: Animal[] same=true
// Animal[20]: Animal[] same as small=true
// int[][]: int[][] isArray=true
// Object[]: Object[]
// typed Object: int[] same=true
