// MYT-735: a cast does not drop the `?`.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
function weigh(Apple a): int { return a.grams; }
Object? o = null;
print(weigh((Apple) o));
