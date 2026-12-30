// MYT-547: getClass() in a hot loop (2400 iterations, past OSR) over mixed
// receivers gives the same answers in both tiers: objects, a subclass, a
// value object, a raw int, an array and a lambda.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface IntOp {
    function apply(int x): int;
}

class Animal {
    public constructor() {
    }
}

class Dog extends Animal {
    public constructor() : super() {
    }
}

value class Vec {
    public int x;

    public constructor(int x) {
        this.x = x;
    }
}

Class animalClass = Class::forName("Animal");
Class dogClass = Class::forName("Dog");
Class vecClass = Class::forName("Vec");
Class intClass = Class::forName("Int");
Class arrayClass = Class::forName("int[]");
Animal plain = new Animal();
Animal dog = new Dog();
Vec vec = new Vec(1);
int[] ints = new int[2];
IntOp op = x -> x + 1;
Class lambdaClass = op.getClass();

int hits = 0;
int names = 0;
for (int i = 0; i < 2400; i = i + 1) {
    int kind = i % 6;
    Class c = lambdaClass;
    Class expected = lambdaClass;
    if (kind == 0) {
        c = plain.getClass();
        expected = animalClass;
    } else if (kind == 1) {
        c = dog.getClass();
        expected = dogClass;
    } else if (kind == 2) {
        c = vec.getClass();
        expected = vecClass;
    } else if (kind == 3) {
        c = i.getClass();
        expected = intClass;
    } else if (kind == 4) {
        c = ints.getClass();
        expected = arrayClass;
    } else {
        c = op.getClass();
    }
    if (c == expected) {
        hits = hits + 1;
    }
    names = names + c.getName().length();
}
print("hits: " + hits);
print("name length sum: " + names);
print("lambda still callable: " + op.apply(41));

// Expected output:
// hits: 2400
// name length sum: 10400
// lambda still callable: 42
