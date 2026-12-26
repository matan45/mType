// MYT-749: a literal stored as a row is built as the row's type, as in a
// declaration. `rows[1] = [1, 2]` was "Type mismatch: cannot assign int[] to Int[]".
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";

class Animal { public constructor() { } public function name(): string { return "animal"; } }
class Dog extends Animal { public constructor() : super() { } @Override public function name(): string { return "dog"; } }

Int[][] rows = new Int[2][2];
rows[1] = [1, 2];
Int first = rows[1][0];
print(first + " " + (rows[1][1] + 1) + " " + (rows[1] isClassOf Int[]));
rows[0] = first.getValue() == 1 ? [3, 4] : [5, 6];
print(rows[0][1]);

Animal[][] cages = new Animal[2][1];
cages[1] = [new Dog()];
cages[1][0] = new Animal();
print(cages[1][0].name());

Int?[][] gaps = new Int?[1][2];
gaps[0] = [1, null];
print(gaps[0][1] == null);

Int[][][] deep = new Int[1][1][2];
deep[0] = [[7, 8]];
print(deep[0][0][1]);

class Table { public Float[][] cells = new Float[1][2]; public constructor() { } }
Table table = new Table();
table.cells[0] = [1.5, 2.5];
print(table.cells[0][1]);
