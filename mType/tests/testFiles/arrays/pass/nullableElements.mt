// MYT-749: `Int?[]` is an array whose elements may be null: declared, created,
// written as a literal, stored in fields, passed, returned and walked.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Shelf {
    public static Int?[] shared = [new Int(1), null];
    private String?[] names;
    public final Int?[]? maybe = null;
    public constructor(int size) { this.names = new String?[size]; }
    public function put(int at, String? name): String? {
        String? before = this.names[at];
        this.names[at] = name;
        return before;
    }
    public function all(): String?[] { return this.names; }
}

function count(Int?[] values): int {
    int found = 0;
    for (Int? value : values) {
        if (value != null) { found += value; }
    }
    return found;
}

function first(Int?[] values): Int? { return values[0]; }

Int?[] a = new Int?[3];
print(a.length + " " + (a[0] == null));
a[1] = new Int(5);
a[2] = 7;
Int? one = a[1];
if (one != null) { print(one + 1); }
print(count(a));
a[1] = null;
print(count(a) + " " + (first(a) == null));

Int?[] literal = [1, null, 3];
print(count(literal));
literal = [null, null];
print(count(literal));

Shelf shelf = new Shelf(2);
print(shelf.put(0, new String("x")) == null);
print(shelf.put(0, null) != null);
print(shelf.all()[0] == null);
print(shelf.maybe == null);
print(count(Shelf::shared));

Int?[][] rows = new Int?[2][2];
rows[0][1] = 4;
print(count(rows[0]) + " " + count(rows[1]));
Int[]?[] missing = new Int[2][];
missing[1] = [new Int(1), new Int(2)];
Int[]? row = missing[1];
print((missing[0] == null) + " " + (row == null ? -1 : row.length));

Object o = a;
Int?[] back = (Int?[]) o;
print(back.length + " " + (o isClassOf Int[]));
