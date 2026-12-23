import * from "../../lib/primitives/String.mt";
// MYT-723: every value behind an interface is an Object, so Object's methods
// are callable on it, typed and checked as on an Object receiver.
interface Named { function name(): string; }
interface More extends Named { }
interface Source<T> { function get(): T; }
interface AppleSource extends Source<Apple> { }

class Apple implements More {
    public function name(): string { return "apple"; }
    public function toString(): string { return "Apple!"; }
    public function hashCode(): int { return 7; }
    public function equals(Object other): bool { return other.toString() == "Apple!"; }
}
class Plain implements More {
    public function name(): string { return "plain"; }
}
value class Coin implements Named {
    private int cents;
    public constructor(int cents) { this.cents = cents; }
    public function name(): string { return "coin"; }
    public function toString(): string { return this.cents + "c"; }
}
class Basket implements AppleSource {
    public function get(): Apple { return new Apple(); }
    public function toString(): string { return "basket"; }
}

More apple = new Apple();
Named plain = new Plain();
Named coin = new Coin(5);
print(apple.toString());
print(apple.hashCode() + 1);
print(apple.equals(new Apple()));
print(apple.equals(plain));
print(plain.equals(plain));
print(plain.equals(apple));
print(plain.hashCode() == plain.hashCode());
print(coin.toString());

AppleSource basket = new Basket();
Source<Apple> source = basket;
print(basket.toString() + " " + source.toString().length());
print(source.get().toString());

Named? maybe = apple;
if (maybe != null) {
    print(maybe.toString());
}
print(maybe?.toString());
string text = apple.toString() + "|" + coin.toString();
print(text);

function describe(Named n): string { return n.name() + "=" + n.toString(); }
print(describe(coin));
