// MYT-749: `Int?[]` as a type argument, behind `isClassOf`, in an override, and
// an unset element where the overload or the operator is chosen first.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/exceptions/NullPointerException.mt";

interface Sink<T> { function put(T value): int; }
class Rows implements Sink<Int?[]> {
    public constructor() { }
    public function put(Int?[] value): int { return value.length; }
}
class Pick {
    public string how;
    public constructor(Int a) { this.how = "Int"; }
    public constructor(string s) { this.how = "string"; }
}
class Base {
    public constructor() { }
    public function hasGap(Object?[] a): bool { return false; }
}
class Child extends Base {
    public constructor() : super() { }
    @Override
    public function hasGap(Object[] a): bool { return a[0] == null; }
}
function <T> same(T x): T { return x; }

Object x = new Rows();
Int?[] b = [new Int(1), null];
Int?[] empty = x isClassOf Rows ? [] : b;
print(empty.length);
Int?[] again = same<Int?[]>(b);
print(again.length);
ArrayList<Int?[]> rows = new ArrayList<Int?[]>();
rows.add(b);
print(rows.get(0)[1] == null);
Sink<Int?[]> sink = new Rows();
print(sink.put(b));

Int[] a = new Int[2];
try { Pick p = new Pick(a[0]); print(p.how); } catch (NullPointerException e) { print(e.getMessage()); }
try { a[0]++; print("no"); } catch (NullPointerException e) { print(e.getMessage()); }
try { a[0] += 1; print("no"); } catch (NullPointerException e) { print(e.getMessage()); }
Base base = new Child();
print(base.hasGap(new Object?[1]));
Object?[] mixed = [new Rows(), null, new Int(1)];
print(mixed.length);
