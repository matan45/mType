// A call of a library's overloaded method converts its arguments to the
// parameters of the overload it runs. They were converted to those of the first
// overload with as many parameters: put(3) passed the int 3 as a float.
import lib "MethodLib";

class Mine extends Press {
    public constructor() : super(5) { }
    public function own(): string { return put(7) + ", " + this.put("own") + ", " + lend(x -> x + 1); }
}
class Square extends Shape {
    public constructor() : super() { }
    @Override public function scale(string s): string { return "square " + s; }
    @Override public function scale(float f): string { return "square " + (f / 2); }
    public function both(Shape other): string { return other.scale(3) + ", " + other.scale("s"); }
}

@EntryPoint
class App {
    public static function main(string[] args): void {
        Press press = new Press();
        print(press.put(3) + ", " + press.put("a") + ", " + press.put(press));
        print(press.lend(x -> x * 2) + ", " + press.lend(() -> 8));
        print(press.all([3, 4]) + ", " + press.all([3.0]) + ", " + press.all(["a", "b"]));
        print(press.draw([]) + press.draw([press, new Mine()]) + press.draw(new Mine()));
        print(press.pair(3, new Mine()) + ", " + press.pair("null ", null));
        print(new Press(3).made + ", " + new Press("b").made + ", " + new Mine().made);
        print(Press::of(3) + ", " + Press::of("c") + ", " + Press::lent(x -> x) + ", " + Press::lent(() -> 9));
        print(new Mine().own() + ", " + new Mine().put(9));
        print(new Square().both(new Square()));

        int same = 0;
        for (int i = 0; i < 3000; i++) {
            if (press.put(3) == "float 1.5" && Press::of(5) == "float 2.5") { same++; }
        }
        print(same);
    }
}
