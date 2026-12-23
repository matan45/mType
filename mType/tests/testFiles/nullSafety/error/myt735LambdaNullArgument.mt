// MYT-735: a lambda gives no null where the method returns a non-null type.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
interface Make { function make(): Apple; }
class Shop {
    public constructor() {}
    public function sell(Make m): int { return m.make().grams; }
}
Shop shop = new Shop();
print(shop.sell(() -> null));
