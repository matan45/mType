// An array of a generic class or interface chooses its overload. A parameter
// `List<Int>[]` was recorded as an interface with that name, which no array fits.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/collections/ArrayList.mt";

class Bag<T> {
    public T value;
    public constructor(T value) { this.value = value; }
    public function same(Bag<T>[] others): string { return "bags " + others.length; }
    public function same(T other): string { return "value"; }
}
class Pick {
    public constructor() { }
    public function size(List<Int>[] lists): string { return "lists " + lists.length; }
    public function size(int n): string { return "int " + n; }
    public function bags(Bag<Int>[] bags): string { return "Int bags " + bags.length; }
    public function bags(Bag<String>[] bags): string { return "String bags " + bags.length; }
    public static function rows(List<Int>[][] grid): string { return "grid " + grid.length; }
    public static function rows(List<Int>[] row): string { return "row " + row.length; }
}
function size(List<Int>[] lists): string { return "lists " + lists.length; }
function size(int n): string { return "int " + n; }

List<Int>[] lists = new List<Int>[2];
List<Int> list = new ArrayList<Int>();
ArrayList<Int> own = new ArrayList<Int>();
Pick pick = new Pick();
print(pick.size(lists) + ", " + pick.size(3) + ", " + size(lists) + ", " + size(4));
print(pick.size([list, list, list]) + ", " + size([list]));
Bag<Int>[] ints = [new Bag<Int>(new Int(1))];
Bag<String>[] strings = [new Bag<String>(new String("a")), new Bag<String>(new String("b"))];
print(pick.bags(ints) + ", " + pick.bags(strings));
print(Pick::rows(new List<Int>[3][2]) + ", " + Pick::rows(lists));
print(new Bag<Int>(new Int(1)).same(ints) + ", " + new Bag<Int>(new Int(1)).same(new Int(2)));

// Expected output:
// lists 2, int 3, lists 2, int 4
// lists 3, lists 1
// Int bags 1, String bags 2
// grid 3, row 2
// bags 1, value
