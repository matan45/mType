// MYT-735: a conditional expression with a null arm is nullable.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
class Tree { public Apple a; public constructor() { this.a = new Apple(1); } }
Tree t = new Tree();
bool c = true;
t.a = c ? null : new Apple(2);
