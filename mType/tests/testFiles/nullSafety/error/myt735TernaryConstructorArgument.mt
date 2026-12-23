// MYT-735: a conditional expression with a null arm is nullable.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
class Tree { public constructor(Apple a) {} }
bool c = true;
Tree t = new Tree(c ? new Apple(1) : null);
