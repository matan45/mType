// Test: calling a method on a nullable superclass-typed receiver without
// a null check must fail at compile time.

class Animal {
    public function speak(): string {
        return "sound";
    }
}

class Dog extends Animal {
    public function speak(): string {
        return "woof";
    }
}

function find(): Animal? { return new Dog(); }
Animal? a = find();
print(a.speak());
