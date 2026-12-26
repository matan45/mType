// MYT-750: near(Dog) before near() in class Dog was a "duplicate method
// signature": the object itself was compared like a parameter.
class Dog {
    public constructor(Dog? other) { }
    public constructor() { }
    public function near(Dog other): string { return "Dog"; }
    public function near(): string { return "nothing"; }
    public function meet(Dog other, int times): string { return "Dog and int"; }
    public function meet(int times): string { return "int"; }
    public static function make(Dog other): string { return "of a Dog"; }
    public static function make(): string { return "of nothing"; }
}

// The other way round.
class Cat {
    public constructor() { }
    public constructor(Cat? other) { }
    public function near(): string { return "nothing"; }
    public function near(Cat other): string { return "Cat"; }
    public function meet(int times): string { return "int"; }
    public function meet(Cat other, int times): string { return "Cat and int"; }
    public static function make(): string { return "of nothing"; }
    public static function make(Cat other): string { return "of a Cat"; }
}

class Node<T> {
    public function join(Node<T> other): string { return "Node"; }
    public function join(): string { return "nothing"; }
}

interface Link {
    function to(Link other): string;
    function to(): string;
}
class Chain implements Link {
    public function to(Link other): string { return "Link"; }
    public function to(Chain other): string { return "Chain"; }
    public function to(): string { return "nothing"; }
}

value class Point {
    int x;
    public constructor(int x) { this.x = x; }
    public function sum(Point other): int { return this.x + other.x; }
    public function sum(): int { return this.x; }
}

Dog dog = new Dog(new Dog());
print(dog.near(dog) + ", " + dog.near() + ", " + dog.meet(dog, 1) + ", " + dog.meet(1));
print(Dog::make(dog) + ", " + Dog::make());
Cat cat = new Cat(new Cat());
print(cat.near(cat) + ", " + cat.near() + ", " + cat.meet(cat, 1) + ", " + cat.meet(1));
print(Cat::make(cat) + ", " + Cat::make());
Node<Dog> node = new Node<Dog>();
print(node.join(node) + ", " + node.join());
Chain chain = new Chain();
Link link = chain;
print(chain.to(chain) + ", " + chain.to(link) + ", " + link.to(chain) + ", " + link.to());
print(new Point(1).sum(new Point(2)) + ", " + new Point(1).sum());
