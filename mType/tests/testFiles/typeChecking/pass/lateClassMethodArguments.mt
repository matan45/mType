// What a method takes does not depend on where its class is declared.
import * from "../../lib/primitives/Int.mt";

class Apple {
    public int grams = 5;
    public constructor() { }
}

class Gala extends Apple {
    public constructor() : super() { }
}

Basket basket = new Basket();
print(basket.put(new Gala(), null, 3));
print(basket.box(7));
print(basket.unbox(new Int(8)));
print(basket.many([1, 2, 3]));
print(basket.pass<Apple>(new Gala()).grams);
print(basket.equals(null));
Crate<Apple> crate = new Crate<Apple>();
print(crate.put(new Gala()).grams);

class Basket {
    public constructor() { }
    public function put(Apple apple, Apple? other, float weight): string {
        return apple.grams + " " + (other == null) + " " + weight;
    }
    public function box(Int value): int { return value.getValue() + 1; }
    public function unbox(int value): int { return value + 1; }
    public function many(int[] values): int { return values.length; }
    public function <T> pass(T value): T { return value; }
}

class Crate<T> {
    public constructor() { }
    public function put(T fruit): T { return fruit; }
}
