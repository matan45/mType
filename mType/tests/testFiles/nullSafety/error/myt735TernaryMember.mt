// MYT-735: a conditional expression with a null arm is nullable.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
bool c = false;
print((c ? null : new Apple(1)).grams);
