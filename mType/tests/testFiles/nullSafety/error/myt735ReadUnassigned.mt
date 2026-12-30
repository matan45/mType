// MYT-735: a variable is assigned before it is read.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
function f(): bool {
    Apple a;
    return a == null;
}
print(f());
