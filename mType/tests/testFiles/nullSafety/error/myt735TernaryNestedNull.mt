// MYT-735: a conditional expression with a null arm is nullable.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
int n = 2;
Apple a = n == 0 ? new Apple(1) : (n == 1 ? new Apple(2) : null);
