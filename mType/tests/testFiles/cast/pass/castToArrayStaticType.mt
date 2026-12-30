// MYT-741: a cast to an array type is an array to the compiler: it can be
// returned, passed, indexed and iterated without a variable in between.
class Apple {
    public int weight;
    public constructor(int weight) { this.weight = weight; }
}
function toRow(Object o): Apple[] { return (Apple[]) o; }
function <A> toOpenRow(Object o): A[] { return (A[]) o; }
function toInts(Object o): int[] { return (int[]) o; }
function toGrid(Object o): Apple[][] { return (Apple[][]) o; }
function asObject(Object o): Object { return (Apple[]) o; }
function count(Apple[] row): int { return row.length; }

class Shelf<T> {
    public Object items;
    public constructor(Object items) { this.items = items; }
    public function row(): T[] { return (T[]) this.items; }
}
interface Rows { function of(Object o): Apple[]; }

Object row = [new Apple(3), new Apple(4)];
print(toRow(row)[1].weight + " " + toOpenRow<Apple>(row)[0].weight + " " + new Shelf<Apple>(row).row()[1].weight);
print(toInts([5, 6])[1] + " " + toGrid(new Apple[2][3])[1].length + " " + (asObject(row) isClassOf Apple[]));
print(count((Apple[]) row) + " " + ((Apple[]) row).length + " " + ((Apple[]) row)[0].weight);
for (Apple apple : (Apple[]) row) { print(apple.weight); }
Rows rows = o -> (Apple[]) o;
print(rows.of(row)[0].weight);
Apple[]? none = (Apple[]) null;
print(none == null);
