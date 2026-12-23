// The class is declared below the call: any object was accepted as an Apple.
class Apple {
    public int grams = 5;
    public constructor() { }
}

class Pear {
    public constructor() { }
}

print("unreachable");
Basket basket = new Basket();
basket.put(new Pear());

class Basket {
    public constructor() { }
    public function put(Apple apple): void { print(apple.grams); }
}
