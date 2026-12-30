// A field, a result or an array element of type Int holds an Int object, also
// when it is written as a primitive. The int itself used to be stored: it was
// no Comparable, and a call through an interface failed on it.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/interfaces/Comparable.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/functional/Supplier.mt";
import * from "../../lib/utils/Lists.mt";

function kind(Object? value): string {
    if (value == null) { return "null"; }
    return (value isClassOf Comparable) ? "object" : "primitive";
}

class Score {
    public Int points = 4;
    public Float ratio = 0.5;
    public Bool won = true;
    public String name = "ann";
    public Int? best = 9;
    public static Int count = 5;
    public Int bonus;
    public Int fromConstructor;
    public int raw = 6;

    public constructor(int bonus, int start) {
        this.bonus = bonus;
        this.fromConstructor = start * 2;
    }

    public function fixed(): Int { return 8; }
    public function read(): Int { return this.raw; }
    public function sum(): Int? { return this.raw + 1; }
    public static function next(): Int { Score::count = 11; return Score::count; }
    public function async later(): Promise<Int> { return this.raw; }
}

// Only stores its parameter: the constructor that is not run as code.
class Cell {
    public Int value;
    public constructor(int value) { this.value = value; }
}

class Plain {
    public int value;
    public constructor(Int value) { this.value = value; }
}

Score score = new Score(7, 3);
print("fields " + kind(score.points) + " " + kind(score.ratio) + " " + kind(score.won) + " " + kind(score.name)
      + " " + kind(score.best) + " " + kind(Score::count));
print("constructor " + kind(score.bonus) + " " + kind(score.fromConstructor) + " " + kind(new Cell(3).value));
print("results " + kind(score.fixed()) + " " + kind(score.read()) + " " + kind(score.sum()) + " " + kind(Score::next())
      + " " + kind(await score.later()));

Function<Score, Int> raw = s -> s.raw;
Supplier<Int> five = () -> 5;
Supplier<Int> six = () -> { return score.raw; };
print("lambdas " + kind(raw.apply(score)) + " " + kind(five.get()) + " " + kind(six.get()));

Int[] numbers = [1, 2];
Int[][] rows = [[3], [4, 5]];
List<Int> list = Lists::of<Int>([1, 2]);
print("arrays " + kind(numbers[0]) + " " + kind(rows[1][1]) + " " + kind(list.get(0)));

score.points = 1;
score.points += 2;
numbers[1] = 6;
numbers[1] += 1;
print("stores " + kind(score.points) + " " + kind(numbers[1]) + " " + score.points + " " + numbers[1]);

// The other direction, and the values themselves.
int back = score.points;
Plain plain = new Plain(12);
print("values " + back + " " + (plain.value + 1) + " " + score.fixed().compareTo(3) + " " + (score.best == 9)
      + " " + (raw.apply(score) + 1) + " " + (list.get(1) == numbers[0]));

Comparable<Int> order = score.points;
print(order.compareTo(new Int(3)));

int total = 0;
for (int i = 0; i < 200; i++) {
    Cell cell = new Cell(i);
    Int step = score.read();
    total += cell.value + step + score.fixed();
}
print("total " + total);

// Expected output:
// fields object object object object object object
// constructor object object object
// results object object object object object
// lambdas object object object
// arrays object object object
// stores object object 3 7
// values 3 13 1 true 7 false
// 0
// total 22700
