// MYT-735: a conditional expression with a null arm is nullable.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
function weigh(Apple a): int { return a.grams; }
bool c = true;
print(weigh(c ? null : new Apple(1)));
