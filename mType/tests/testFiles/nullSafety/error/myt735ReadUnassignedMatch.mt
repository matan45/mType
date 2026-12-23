// MYT-735: a variable is assigned before it is read.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
function f(int n): int {
    Apple a;
    match (n) {
        case 0 -> { a = new Apple(1); }
        default -> { print("none"); }
    }
    return a.grams;
}
print(f(0));
