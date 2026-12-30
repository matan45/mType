// MYT-612: an array literal that flows into an array type takes that type
// when every element fits it, which is how it is built. It was typed from its
// first element, so these were rejected ("Array covariance violation",
// "Array dimension mismatch"). A literal without a target whose elements have
// different classes is an Object[], as built (it was typed Dog[]).
class Animal {
    public constructor() { }
    public function sound(): string { return "..."; }
}

class Dog extends Animal {
    public constructor() : super() { }
    public function sound(): string { return "woof"; }
}

class Cat extends Animal {
    public constructor() : super() { }
    public function sound(): string { return "meow"; }
}

function pick(Animal[] xs, int i): string {
    return xs[i].sound();
}

function make(Dog d, Cat c): Animal[] {
    return [c, d];
}

Dog dogVar = new Dog();
Cat catVar = new Cat();
Animal[] a = [dogVar, catVar];
Animal?[] b = [new Dog(), null];
Animal[][] g = [[new Dog()], [new Cat()]];
Object x = new Dog();
Object[] o = [[1, 2], [x]];
print(a[1].sound());
print(b[1] == null);
print(g[1][0].sound());
print(o.length);

string last = "";
for (int i = 0; i < 300; i = i + 1) {
    last = pick([dogVar, catVar], i % 2);
}
print(last);
print(make(dogVar, catVar)[0].sound());

function mixedLength(): int {
    mixed = [new Dog(), new Cat()];
    Object first = mixed[0];
    return mixed.length;
}
print(mixedLength());

// Expected output:
// meow
// true
// meow
// 2
// meow
// meow
// 2
