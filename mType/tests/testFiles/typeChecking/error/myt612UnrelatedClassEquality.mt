// MYT-612: two references that can never point at the same object (unrelated
// classes) still cannot be compared, and the error names the classes.
class Dog {
    public constructor() { }
}

class Car {
    public constructor() { }
}

Dog d = new Dog();
Car c = new Car();
print(d == c);
