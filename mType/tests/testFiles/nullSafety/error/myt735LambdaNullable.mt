// MYT-735: a lambda gives no null where the method returns a non-null type.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
interface Make { function make(): Apple; }
Apple? maybe = null;
Make m = () -> maybe;
print(m.make() == null);
