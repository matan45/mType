// MYT-553: Field.set converts the value as an invoke argument is converted:
// Int unboxes to int, int widens to float, int boxes to Int, a raw int
// passes to Object, a lambda fits a functional interface, a subclass fits
// its base class, and a type-parameter field takes its erasure. A mirror
// of a shadowed field writes the declaring class's own slot.
import * from "../../lib/reflect/Array.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

interface IntOp {
    function apply(int x): int;
}

class Animal {
    public string name;

    public constructor(string name) {
        this.name = name;
    }
}

class Dog extends Animal {
    public constructor(string name) : super(name) { }
}

class Holder<T> {
    public T item;

    public constructor(T item) {
        this.item = item;
    }
}

class Base {
    public string tag;

    public constructor() {
        this.tag = "base";
    }
}

class Mid extends Base {
    public string tag;

    public constructor() : super() {
        this.tag = "mid";
    }

    public function baseTag(): string {
        return super.tag;
    }
}

class Bag {
    public int count;
    public float weight;
    public Int boxed;
    public Object anything;
    public IntOp op;
    public Animal pet;

    public constructor() {
        this.count = 0;
        this.weight = 0.5;
        this.boxed = new Int(0);
        this.anything = new Animal("none");
        this.op = x -> x;
        this.pet = new Animal("cat");
    }
}

Bag bag = new Bag();
Class cls = Class::forName("Bag");
Object[] raw = new Object[2];
int[] five = [5];
string[] text = ["via Base"];
raw[0] = Array::get(five, 0);  // a raw int
raw[1] = Array::get(text, 0);  // a raw string

cls.getField("count").set(bag, new Int(41));
print("Int -> int: " + bag.count);
cls.getField("weight").set(bag, raw[0]);
print("int -> float: " + (bag.weight / 2.0));
cls.getField("boxed").set(bag, raw[0]);
print("int -> Int: " + bag.boxed.getValue());
cls.getField("anything").set(bag, raw[0]);
print("int -> Object: " + bag.anything);
IntOp triple = x -> x * 3;
cls.getField("op").set(bag, triple);
print("lambda -> IntOp: " + bag.op.apply(4));
cls.getField("pet").set(bag, new Dog("rex"));
print("Dog -> Animal: " + bag.pet.name);

Holder<Int> holder = new Holder<Int>(new Int(1));
Class::forName("Holder").getField("item").set(holder, new Int(9));
print("T field: " + holder.item.getValue());

Mid mid = new Mid();
Field baseTag = Class::forName("Base").getField("tag");
baseTag.set(mid, raw[1]);
print("Base slot: " + mid.baseTag() + ", Mid slot: " + mid.tag);
print("Base mirror reads: " + baseTag.get(mid) + ", Mid mirror reads: " + Class::forName("Mid").getField("tag").get(mid));

// Expected output:
// Int -> int: 41
// int -> float: 2.5
// int -> Int: 5
// int -> Object: 5
// lambda -> IntOp: 12
// Dog -> Animal: rex
// T field: 9
// Base slot: via Base, Mid slot: mid
// Base mirror reads: via Base, Mid mirror reads: mid
