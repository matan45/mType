// A class may add overloads of Object's methods with other argument counts.
interface Same {
    function equals(int a, int b): bool;
}

class Pet {
    public function hashCode(int seed): int {
        return seed;
    }

    public function equals(int a, int b): bool {
        return a == b;
    }
}

class Dog extends Pet {
}

class Holder<T extends Same> {
    private T value;

    constructor(T value) {
        this.value = value;
    }

    public function same(): bool {
        return this.value.equals(2, 2);
    }
}

class Twin implements Same {
    public function equals(int a, int b): bool {
        return a == b;
    }
}

Dog d = new Dog();
print(d.hashCode(4));
print(d.equals(1, 1));
print(d.equals(d));
print(d.hashCode() == d.hashCode());
print(new Holder<Twin>(new Twin()).same());
