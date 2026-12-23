// A one-letter class is a class, and a type parameter of that name still hides it.
class A {
    public int n = 1;

    constructor(int n) {
        this.n = n;
    }

    public function get(): int {
        return this.n;
    }

    public static function make(int n): A {
        return new A(n);
    }
}

class Box<A> {
    private A value;

    constructor(A value) {
        this.value = value;
    }

    public function text(): string {
        return this.value.toString();
    }

    public function getValue(): A {
        return this.value;
    }
}

class Pet {
    public function toString(): string {
        return "pet";
    }

    public function bark(): string {
        return "woof";
    }
}

print(A::make(5).get());
Box<Pet> box = new Box<Pet>(new Pet());
print(box.text());
print(box.getValue().bark());
