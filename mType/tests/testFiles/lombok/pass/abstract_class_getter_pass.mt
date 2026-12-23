// @Getter on an abstract class: every concrete subclass inherits getSides().
@Getter
abstract class Shape {
    protected int sides;
    abstract function name(): string;
}

class Triangle extends Shape {
    public function name(): string {
        return "triangle";
    }
}

Triangle t = new Triangle();
print(t.getSides());
