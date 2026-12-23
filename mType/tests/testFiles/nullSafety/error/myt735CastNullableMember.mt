// MYT-735: a cast does not drop the `?`.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
Object? o = null;
print(((Apple) o).grams);
