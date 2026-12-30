// MYT-735: a variable is assigned before it is read.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
function f(bool c): int {
    Apple a;
    if (c) { a = new Apple(1); }
    return a.grams;
}
print(f(true));
