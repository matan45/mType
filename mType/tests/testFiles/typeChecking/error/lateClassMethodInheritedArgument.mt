// Both the class and the parent that declares the method come later.
class Apple {
    public constructor() { }
}

class Pear {
    public constructor() { }
}

print("unreachable");
AppleBasket basket = new AppleBasket();
basket.put(new Pear());

class AppleBasket extends Basket<Apple> {
    public constructor() { }
}

class Basket<T> {
    public constructor() { }
    public function put(T fruit): void { }
}
