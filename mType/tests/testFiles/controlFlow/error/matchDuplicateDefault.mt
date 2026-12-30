class Shape { }
class Holder {
    public function f(Shape s): void {
        match (s) {
            default -> { print("a"); }
            default -> { print("b"); }
        }
    }
}
new Holder().f(new Shape());
