// MYT-735: a lambda gives no null where the method returns a non-null type.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
interface Make { function make(int n): Apple; }
Make m = n -> { if (n > 0) { return new Apple(n); } return null; };
print(m.make(0) == null);
