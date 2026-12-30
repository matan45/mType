// MYT-735: a cast does not drop the `?`.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
class Red extends Apple { public constructor() : super(1) {} }
function f(Apple? maybe): Red { return (Red) maybe; }
print(f(new Red()).grams);
