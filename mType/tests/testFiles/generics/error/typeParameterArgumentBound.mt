// An Item is an Apple, as its bound says, and no Pear.
class Apple { public constructor() { } }
class Pear { public constructor() { } }

class Shop {
    public constructor() { }
    public function take(Pear p): string { return "pear"; }
    public function <Item extends Apple> go(Item x): string { return this.take(x); }
}
print(new Shop().go<Apple>(new Apple()));
