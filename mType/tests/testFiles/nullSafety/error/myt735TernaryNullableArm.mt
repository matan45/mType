// MYT-735: a conditional expression with a null arm is nullable.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
Apple? maybe = null;
bool c = true;
Apple a = c ? maybe : new Apple(1);
