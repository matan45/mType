// MYT-735: a variable is assigned before it is read.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
function f(int n): int {
    Apple a;
    while (true) {
        if (n > 0) { break; }
        a = new Apple(1);
        break;
    }
    return a.grams;
}
print(f(0));
