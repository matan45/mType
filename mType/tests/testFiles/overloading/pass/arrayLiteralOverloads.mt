// An array literal has no type of its own: it takes the array type of the
// overload that all its elements fit, as an argument of a method without
// overloads does. Elements of two classes, or none at all, fitted no overload.
import * from "../../lib/primitives/Int.mt";

interface Shape { function area(): int; }
class Circle implements Shape { public constructor() { } public function area(): int { return 3; } }
class Square implements Shape { public constructor() { } public function area(): int { return 4; } }
class Tile extends Square { public constructor() : super() { } }
interface Flat { }
class Slab extends Square implements Flat { public constructor() : super() { } }

function total(Shape[] shapes): int {
    int sum = 0;
    for (Shape shape : shapes) { sum += shape.area(); }
    return sum;
}

class Canvas {
    private int sum;
    public constructor() { this.sum = 0; }
    public constructor(Shape shape) { this.sum = shape.area(); }
    public constructor(Shape[] shapes) { this.sum = total(shapes); }
    public function draw(Shape shape): Canvas { this.sum += shape.area(); return this; }
    public function draw(Shape[] shapes): Canvas { this.sum += total(shapes); return this; }
    public function area(): int { return this.sum; }
    public function rows(Shape[][] grid): string { return "grid " + grid.length; }
    public function rows(Shape shape): string { return "shape"; }
    public static function of(Shape shape): string { return "one " + shape.area(); }
    public static function of(Shape[] shapes): string { return "all " + total(shapes); }
    public function named(Shape[] shapes, string name): string { return name + shapes.length; }
    public function named(Shape[] shapes, int count): string { return "" + count; }
}
function add(Shape shape): string { return "one " + shape.area(); }
function add(Shape[] shapes): string { return "all " + total(shapes); }

print(new Canvas().draw(new Circle()).draw([new Circle(), new Square()]).draw([]).area());
print(new Canvas([new Circle(), new Tile()]).area() + ", " + new Canvas([]).area());
print(Canvas::of([new Circle(), new Square()]) + ", " + Canvas::of([]) + ", " + Canvas::of(new Tile()));
print(add([new Tile(), new Circle()]) + ", " + add([]) + ", " + add(new Circle()));
print(new Canvas().rows([[new Circle(), new Square()], [new Circle()], []]));
print(new Canvas().named([new Circle(), new Square()], "two ") + ", " + new Canvas().named([new Circle(), new Square()], 7));

// The array type nearest to the elements wins, as for single arguments.
class Pick {
    public constructor() { }
    public function near(Object?[] a): string { return "Object[]"; }
    public function near(Shape?[] a): string { return "Shape[]"; }
    public function near(Square?[] a): string { return "Square[]"; }
    public function some(Object o): string { return "Object"; }
    public function some(Shape[] a): string { return "Shape[]"; }
    public function any(Object o): string { return "Object"; }
    public function any(Object[] a): string { return "Object[]"; }
    public function any(Object[][] a): string { return "Object[][]"; }
    public function grid(Square[][] a): string { return "Square[][]"; }
    public function grid(Flat[][] a): string { return "Flat[][]"; }
    public function number(float[] a): string { return "float[] " + a.length; }
    public function number(int[] a): string { return "int[] " + a.length; }
    public function text(string[] a): string { return "string[] " + a.length; }
    public function text(string s): string { return "string"; }
    public function boxes(Int?[] a): string { return "Int[] " + a[1]; }
    public function boxes(int n): string { return "int"; }
}
Pick pick = new Pick();
print(pick.near([new Square(), new Tile()]) + " " + pick.near([new Tile(), new Circle()]) + " "
    + pick.near([new Circle(), pick]) + " " + pick.near([null, new Square()]));
print(pick.some([new Circle(), new Square()]) + " " + pick.some([pick, new Square()]));
print(pick.any([pick]) + " " + pick.any([[pick]]) + " " + pick.any(pick) + " " + pick.grid([[new Slab()]]));
print(pick.number([1, 2]) + ", " + pick.number([1, 2.5]) + ", " + pick.number([]));
print(pick.text([]) + ", " + pick.text(["a", "b"]) + ", " + pick.text("a"));
Shape?[] gap = [null, new Circle()];
print(gap.length + " " + gap[1]?.area());
print(pick.boxes([1, null]) + ", " + pick.boxes([null, 2]) + ", " + pick.boxes(3));

// Expected output:
// 10
// 7, 0
// all 7, all 0, one 4
// all 7, all 0, one 3
// grid 3
// two 2, 7
// Square[] Shape[] Object[] Square[]
// Shape[] Object
// Object[] Object[][] Object Flat[][]
// int[] 2, float[] 2, int[] 0
// string[] 0, string[] 2, string
// 2 3
// Int[] null, Int[] 2, int
