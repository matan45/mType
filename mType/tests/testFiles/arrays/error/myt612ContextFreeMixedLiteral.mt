// MYT-612: a literal without a target type whose elements have different
// classes is an Object[] (that is how it is built). It was typed from its
// first element, so a Dog-only method compiled on an element that is a Cat
// and failed at run time.
class Animal {
    public constructor() { }
}

class Dog extends Animal {
    public constructor() : super() { }
    public function bark(): string { return "woof"; }
}

class Cat extends Animal {
    public constructor() : super() { }
}

function go(): string {
    mixed = [new Dog(), new Cat()];
    return mixed[1].bark();
}

print(go());
