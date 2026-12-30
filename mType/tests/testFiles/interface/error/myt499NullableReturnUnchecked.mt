// MYT-499: `T last()` of a Source<Apple?> returns `Apple?`, so its result needs
// a null check before use.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
interface Source<T> {
    function last(): T;
}
class EmptySource implements Source<Apple?> {
    public function last(): Apple? { return null; }
}
Source<Apple?> source = new EmptySource();
print(source.last().grams);
