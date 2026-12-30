// MYT-735: a cast does not drop the `?`.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
Apple? maybe = null;
Apple a = (Apple) maybe;
print(a.grams);
