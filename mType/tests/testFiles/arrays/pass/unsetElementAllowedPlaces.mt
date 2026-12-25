// MYT-749: where a value that may be null is accepted, an element that was
// never set is read as null: nothing raises here.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Keeper {
    public static Int? shared = null;
    public Int? kept;
    public Int? started = (new Int[1])[0];
    public constructor(Int? kept) { this.kept = kept; }
    public function keep(Int? value): Int? { this.kept = value; return value; }
    public function own(Int[] items): Int? { return keep(items[0]); }
    public static function show(Int? value): bool { return value == null; }
}
class Child extends Keeper {
    public constructor(Int[] items) : super(items[0]) { }
    @Override public function keep(Int? value): Int? { return super.keep(value); }
    public function up(Int[] items): Int? { return super.keep(items[0]); }
}
class Holder<T> {
    public T item;
    public constructor(T item) { this.item = item; }
    public function set(T item): void { this.item = item; }
}
class Pick {
    public string how;
    public constructor(Int? value) { this.how = "nullable Int"; }
    public constructor(Object value) { this.how = "Object"; }
}
interface Source { function get(Int[] items): Int?; }
interface Sink { function take(Int? value): bool; }

function isNull(Int? value): bool { return value == null; }
function <T> same(T a): bool { return a == null; }
function pass(Int[] items): Int? { return items[0]; }

Int[] a = new Int[1];
String[] s = new String[1];
print(a[0] == null);
print(null != a[0]);
print(a[0] == new Int(1));
Int? x = a[0];
print(x == null);
x = a[0];
Int?[] wide = [a[0], new Int(2)];
wide[1] = a[0];
print(wide[1] == null);
print(isNull(a[0]));
print(isNull(true ? a[0] : new Int(1)));
print(same<Int?>(a[0]));
print(pass(a) == null);
print(a[0]?.toString() == null);
print(s[0]?.length() == null);

Keeper keeper = new Keeper(a[0]);
print(keeper.kept == null);
print(keeper.started == null);
keeper.kept = a[0];
Keeper::shared = a[0];
print(keeper.keep(a[0]) == null);
print(keeper.own(a) == null);
print(Keeper::show(a[0]));
print(new Child(a).up(a) == null);
print(new Pick(a[0]).how);
Holder<Int?> holder = new Holder<Int?>(a[0]);
holder.set(a[0]);
holder.item = a[0];
print(holder.item == null);
Source source = (items) -> items[0];
print(source.get(a) == null);
Source block = (items) -> { return items[0]; };
print(block.get(a) == null);
Sink sink = (value) -> value == null;
print(sink.take(a[0]));

print(a[0]);
print("text " + a[0]);
print(a[0] + " text");
print("a " + a[0] + " b " + s[0]);
print($"hole {a[0]} and {s[0]}");
string text = "t";
text += a[0];
print(text);
print(a[0] isClassOf Int);
match (a[0]) {
    case null -> { print("matched null"); }
    default -> { print("matched a value"); }
}
for (Int? each : a) { print(each == null); }
