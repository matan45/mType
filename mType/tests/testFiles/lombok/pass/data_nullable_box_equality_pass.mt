// Generated equality with nullable wrapper fields: null on one side only is
// unequal. The equals of Int and String take no null.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

@Data
class Row {
    private Int? count;
    private String? name;
    public constructor(Int? count, String? name) { this.count = count; this.name = name; }
}
class Plain {
    public Int? count;
    public constructor(Int? count) { this.count = count; }
}
class Holder<T> {
    public T item;
    public constructor(T item) { this.item = item; }
}

Row a = new Row(1, null);
print(a.equals(new Row(1, null)) + " " + a.equals(new Row(null, null)) + " " + new Row(null, null).equals(a));
print(a.equals(new Row(1, "x")) + " " + new Row(1, "x").equals(a) + " " + new Row(null, "x").equals(new Row(null, "x")));
print(new Plain(3).equals(new Plain(null)) + " " + new Plain(null).equals(new Plain(3)) + " " + new Plain(3).equals(new Plain(3)));
print(new Holder<Int?>(3).equals(new Holder<Int?>(null)) + " " + new Holder<Int?>(null).equals(new Holder<Int?>(null)));
int hits = 0;
for (int i = 0; i < 2000; i++) { if (a.equals(new Row(null, null))) { hits++; } }
print(hits);
