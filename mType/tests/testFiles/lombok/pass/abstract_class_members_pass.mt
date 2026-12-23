// Every Lombok annotation but @Builder on an abstract class.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

@Getter
@Setter
@ToString
@NoArgsConstructor
@AllArgsConstructor
abstract class Shape {
    protected string label;
    protected int sides;
    public abstract function area(): int;
}

@AllArgsConstructor
@Getter
class Square extends Shape {
    private int width;
    public function area(): int { return this.width * this.width; }
}

class Dot extends Shape {
    public constructor() : super() { }
    public function area(): int { return 0; }
}

// The builder of a concrete class sets the fields it inherits.
@Builder
class Box extends Shape {
    public int depth;
    public function area(): int { return this.depth; }
}

@Data
abstract class Tagged<T> {
    private final T tag;
    private int count;
}

class Crate extends Tagged<String> {
    public constructor(String tag) : super(tag) { }
}

@Data
class Barrel extends Tagged<String> {
    private int litres;
    public constructor(String tag, int litres) : super(tag) { this.litres = litres; }
}

// Methods only: equality is over the fields of the subclass.
abstract class Named {
    public abstract function name(): string;
}

@Data
class Person extends Named {
    private final string first;
    public function name(): string { return this.first; }
}

Square square = new Square("sq", 4, 3);
Shape shape = square;
shape.setSides(5);
print(shape.getLabel() + " " + shape.getSides() + " " + square.getWidth() + " " + shape.area());
print(shape.toString());
print(new Dot().getSides());
Box box = Box::builder().label("b").sides(6).depth(7).build();
print(box.getLabel() + box.getSides() + box.area());

Crate a = new Crate("x");
Crate b = new Crate("x");
print(a.getTag().toString() + " " + a.getCount());
print(a.equals(b) + " " + (a.hashCode() == b.hashCode()));
b.setCount(2);
print(a.equals(b));
print(b.toString());

Barrel c = new Barrel("y", 1);
print(c.equals(new Barrel("y", 1)) + " " + c.equals(new Barrel("y", 2)) + " " + c.equals(new Barrel("z", 1)));
print(new Person("Ann").equals(new Person("Ann")) + " " + new Person("Ann").equals(new Person("Bob")));

int sum = 0;
for (int i = 0; i < 20000; i++) {
    shape.setSides(i % 7);
    sum = sum + shape.getSides();
}
print(sum);
