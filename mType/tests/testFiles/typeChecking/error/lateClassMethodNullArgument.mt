// The class is declared below the call: its arguments were not checked.
class Apple {
    public int grams = 5;
    public constructor() { }
}

print("unreachable");
Basket basket = new Basket();
basket.put(null);

class Basket {
    public constructor() { }
    public function put(Apple apple): void { print(apple.grams); }
}
