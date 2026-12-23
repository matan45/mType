// A type parameter hides a class of the same name, whatever its length.
class A {
    public function hi(): string {
        return "A";
    }
}

class Elem {
    public function hi(): string {
        return "Elem";
    }
}

class Pet {
    public function bark(): string {
        return "woof";
    }
}

interface Maker<A> {
    function make(): A;
}

interface Task<A> {
    function run(A value): void;
}

class Box<A> {
    public A value;

    constructor(A value) {
        this.value = value;
    }

    public function get(): A {
        return this.value;
    }

    public function each(Task<A> task): void {
        task.run(this.value);
    }
}

class Tools {
    public static function <A> same(A a): A {
        return a;
    }
}

function <A> pick(A a): A {
    return a;
}

function <Elem> choose(Elem a): Elem {
    return a;
}

print(pick<Pet>(new Pet()).bark());
print(pick(new Pet()).bark());
print(choose<Pet>(new Pet()).bark());
print(choose(new Pet()).bark());
print(Tools::same<Pet>(new Pet()).bark());
print(Tools::same(new Pet()).bark());
Maker<Pet> maker = () -> new Pet();
print(maker.make().bark());
Box<Pet> box = new Box<Pet>(new Pet());
print(box.get().bark());
print(box.value.bark());
box.each(p -> print(p.bark()));
print(pick(new A()).hi());
print(pick(3) + 1);
print(pick("a") + "b");
