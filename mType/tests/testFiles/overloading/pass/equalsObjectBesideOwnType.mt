import * from "../../lib/Object.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

// MYT-750: a call of equals through Object, an interface or a type parameter
// runs the class's equals(Object), also when equals(Point) stands before it.
class First {
    public int x;
    public constructor(int x) { this.x = x; }
    public function equals(First other): bool { print("First.equals(First)"); return this.x == other.x; }
    @Override public function equals(Object other): bool { print("First.equals(Object)"); return true; }
    @Override public function hashCode(): int { return 1; }
}
class Last {
    public int x;
    public constructor(int x) { this.x = x; }
    @Override public function equals(Object other): bool { print("Last.equals(Object)"); return true; }
    public function equals(Last other): bool { print("Last.equals(Last)"); return this.x == other.x; }
    @Override public function hashCode(): int { return 1; }
}
interface Marked { }
class FirstKid extends First implements Marked { public constructor() : super(1) { } }

function compare(Object x, Object y): bool { return x.equals(y); }
function <T> compareAs(T x, T y): bool { return x.equals(y); }

First first = new First(1);
print(compare(first, new First(2)));
print(compare(first, new String("x")));
print(compareAs<First>(first, new First(3)));
print(compare(new Last(1), new Last(2)));
print(compareAs<Last>(new Last(1), new Last(2)));
Marked marked = new FirstKid();
print(marked.equals(marked));
// The static type is the class: the overloads of the call count.
print(first.equals(new First(2)));

value class Cell {
    public int x;
    public constructor(int x) { this.x = x; }
    public function equals(Cell other): bool { print("Cell.equals(Cell)"); return this.x == other.x; }
    @Override public function equals(Object other): bool { print("Cell.equals(Object)"); return true; }
    @Override public function hashCode(): int { return 1; }
}
Object cell = new Cell(1);
print(cell.equals(new Cell(2)));
print(new Cell(1).equals(new Cell(2)));

// Without an equals(Object) of its own, the class's equals(Only) answers for
// an argument that it takes, and Object's for any other.
class Only {
    public int x;
    public constructor(int x) { this.x = x; }
    public function equals(Only other): bool { print("Only.equals(Only)"); return this.x == other.x; }
    @Override public function hashCode(): int { return 1; }
}
print(compare(new Only(1), new Only(1)));
print(compare(new Only(1), new String("x")));

class Quiet {
    public int x;
    public constructor(int x) { this.x = x; }
    public function equals(Quiet other): bool { return false; }
    @Override public function equals(Object other): bool { return this.x == 1; }
    @Override public function hashCode(): int { return 1; }
}
int equal = 0;
for (int i = 0; i < 400; i++) {
    if (compareAs<Quiet>(new Quiet(i % 2), new Quiet(5))) { equal++; }
    if (compare(new Quiet(i % 2), new Quiet(5))) { equal++; }
}
print(equal);
