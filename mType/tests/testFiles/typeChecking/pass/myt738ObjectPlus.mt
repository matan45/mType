// MYT-738: `+` with an object that is no box is a string, whatever the other
// operand is. `point + 1.5` was typed as float and `point + 1` as nothing, so
// the first could not be stored in a string and both fitted a number.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

interface Named { function name(): string; }

class Point implements Named {
    public int x;
    public constructor(int x) { this.x = x; }
    public function name(): string { return "point"; }
    @Override
    public function toString(): string { return "P" + this.x; }
    public function plus(): string { return this + 1.5; }
}

value class Cell {
    public int row;
    public constructor(int row) { this.row = row; }
    @Override
    public function toString(): string { return "C" + this.row; }
}

abstract class Shape {
    public abstract function sides(): int;
    @Override
    public function toString(): string { return "S" + this.sides(); }
}
class Square extends Shape {
    public constructor() {}
    @Override
    public function sides(): int { return 4; }
}

class Holder {
    public string text = "h";
    public string[] parts = ["a", "b"];
    public constructor() {}
}

function withPrimitives(Point p, int i, float f, bool b): string {
    string right = p + i;
    right = right + "," + (p + f) + "," + (p + b) + "," + (p + 1) + "," + (p + 1.5) + "," + (p + "s");
    string left = i + p;
    left = left + "," + (f + p) + "," + (b + p) + "," + (1 + p) + "," + (1.5 + p) + "," + ("s" + p);
    return right + " " + left;
}

function withObjects(Point p, Cell c, Shape s, Named n): string {
    string all = p + p;
    all = all + "," + (p + c) + "," + (c + 1.5) + "," + (s + 1) + "," + (1.5 + s) + "," + (n + 2) + "," + (true + n);
    string boxes = p + new Int(1);
    boxes = boxes + "," + (p + new Float(1.5)) + "," + (new Int(2) + p) + "," + (new Bool(true) + c);
    return all + " " + boxes;
}

function <T extends Named> bounded(T item, float f): string { return item + f; }
function <T extends Shape> shape(int i, T item): string { string text = i + item; return text; }

// The overload of the text runs, not the one of the number.
function kind(float x): string { return "float " + x; }
function kind(int x): string { return "int " + x; }
function kind(string x): string { return "string " + x; }

function contexts(Point p, int i): string {
    string[] all = [p + 1, 2.5 + p];
    string chosen = i > 0 ? p + 1.5 : "none";
    string chain = p + 1 + 2.5 + i;
    string sums = 1 + 2 + p + 3 + 4;
    String boxed = p + 1.5;
    string text = "t";
    text += p;
    text += 1.5;
    Holder holder = new Holder();
    holder.text += p + 1;
    holder.parts[1] += p + 0.5;
    return all[0] + all[1] + " " + chosen + " " + chain + " " + sums + " " + boxed + " " + text + " " + holder.text + " " +
           holder.parts[1] + " " + kind(p + 1.5) + " " + kind(p + 1) + " " + (p + 1.5 == "P1" + 1.5) + " " + (p + i).length();
}

// A lambda that stands for an interface is such an object too.
interface Source { function get(): int; }
function source(Source s): string { string text = s + 1; return text + (1.5 + s); }

// What may be a number is added after a cast (MYT-755).
function sum(Object a, int b): int { return (Int) a + b; }
function <T> total(T a, T b): int { return (Int) a + (Int) b; }

for (int round = 1; round < 4; round++) {
    Point p = new Point(round);
    print(withPrimitives(p, round, 1.5, round == 1));
    print(withObjects(p, new Cell(round), new Square(), p));
    print(bounded<Point>(p, 0.5) + " " + shape<Square>(round, new Square()) + " " + p.plus());
    print(contexts(p, round));
    int value = round;
    print(source(() -> value));
    print(sum(new Int(round), 2) + " " + total<Int>(new Int(round), new Int(3)));
}
