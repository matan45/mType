// MYT-735: a conditional expression with a null arm is nullable.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
function pick(bool c): Apple { return c ? null : new Apple(1); }
print(pick(false).grams);
