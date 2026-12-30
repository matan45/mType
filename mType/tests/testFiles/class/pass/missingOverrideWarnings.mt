// Which methods get the missing-@Override warning (MT-W2002): those that
// override a parent's, whatever their parameters are. DiagnosticsTestSuite
// checks the lines; the calls show which method runs.
import * from "../../lib/primitives/Int.mt";

class Fruit {
    public constructor() {}
    public function weigh(int count): int { return count; }
    public function mix(Fruit other, int count): string { return "fruit mix"; }
    public function peel(): string { return "fruit peel"; }
    private function core(int count): string { return "fruit core"; }
}

class Shelf<T> {
    public constructor() {}
    public function put(T item): string { return "shelf put"; }
    public function <U> tag(U label): string { return "shelf tag"; }
}

class Apple extends Fruit {
    public constructor(): super() {}
    // The same parameters: overrides.
    public function weigh(int count): int { return count * 2; }
    public function mix(Fruit other, int count): string { return "apple mix"; }
    // Other parameters, or a private method in the parent: do not.
    public function peel(int times): string { return "apple peel"; }
    public function core(int count): string { return "apple core"; }
}

class AppleShelf extends Shelf<Apple> {
    public constructor(): super() {}
    // T is Apple here.
    public function put(Apple item): string { return "apple put"; }
    // The annotation is accepted where the warning asks for it.
    @Override
    public function <V> tag(V label): string { return "apple tag"; }
}

Fruit fruit = new Apple();
print(fruit.weigh(3) + " " + fruit.mix(fruit, 1) + " " + fruit.peel());
Shelf<Apple> shelf = new AppleShelf();
print(shelf.put(new Apple()) + " " + shelf.tag<Int>(new Int(1)));
