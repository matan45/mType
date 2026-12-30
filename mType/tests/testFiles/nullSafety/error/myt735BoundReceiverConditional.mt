// MYT-735: a field of a non-null type argument takes no null.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
class Box<T> {
    public T v;
    public constructor(T v) { this.v = v; }
}
Box<Apple> b = new Box<Apple>(new Apple(1));
bool c = true;
b.v = c ? null : new Apple(2);
