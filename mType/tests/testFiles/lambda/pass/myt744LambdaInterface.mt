// MYT-744: a lambda keeps the interface it was made for, whatever holds it.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Num { function run(int n): int; }
interface Printer { function show(int page): int; }
interface Child extends Num { }
interface Fn<A, B> { function apply(A a): B; }
interface Swapped<X, Y> extends Fn<Y, X> { }

function kinds(Object o): string {
    return (o isClassOf Num) + " " + (o isClassOf Printer) + " " + (o isClassOf Child) + " " + (o isClassOf Object);
}
function castFails(Object o): string {
    try {
        Printer p = (Printer) o;
        return "cast to Printer";
    } catch (Exception e) {
        return e.getMessage();
    }
}

Num num = n -> n + 1;
Object held = num;
print(kinds(held));
print(((Num) held).run(1));
print(castFails(held));
Child child = n -> n + 2;
print(kinds(child));
print(((Num) ((Object) child)).run(1));
Printer printer = page -> page * 10;
print(castFails(printer));
Object none = n -> n;
print(kinds(none));
print(castFails(none));

// Two views of a lambda are the same object.
Num again = (Num) held;
print(again == num);
print(held.equals(again));
print(held.getClass() == printer.getClass());

// Every place a lambda can stand in says what it is.
class Holder {
    public Object? kept;
    public Num field;
    public constructor(Num field) { this.field = field; }
    public function get(): Num { return n -> this.field.run(n); }
}
function object(Object o): Object { return o; }
function asNum(Num n): Object { return n; }
Num[] nums = [n -> n, n -> n * 2];
bool yes = nums.length == 2;
Object[] places = [asNum(n -> n), nums[1], new Holder(n -> n).field, new Holder(n -> n).get(),
                   (Num) (n -> n), yes ? num : child];
string found = "";
for (Object place : places) { found = found + kinds(place) + ", "; }
print(found);
print(kinds(object(n -> n)));

// Type arguments: closed ones, and those of the function or object that made it.
Fn<Int, String> text = n -> "n" + n.getValue();
Object open = text;
print((open isClassOf Fn) + " " + (open isClassOf Fn<Int, String>) + " " + (open isClassOf Fn<String, Int>));
Swapped<String, Int> swapped = n -> "s" + n.getValue();
open = swapped;
print((open isClassOf Fn<Int, String>) + " " + (open isClassOf Swapped<Int, String>));
print(((Fn<Int, String>) open).apply(new Int(4)).getValue());

function <T> same(): Fn<T, T> { return x -> x; }
class Maker<T> {
    public constructor() { }
    public function make(): Fn<T, Int> { return x -> 7; }
    public function nested(): Fn<Int, Fn<T, T>> { return n -> (x -> x); }
    public function block(): Fn<Int, Fn<T, T>> { return n -> { return n.getValue() > 0 ? (x -> x) : (y -> y); }; }
    public function own(Object o): bool { return o isClassOf Fn<T, Int>; }
}
class Texts extends Maker<String> {
    public constructor() { }
}
function describe(Object o): string {
    return (o isClassOf Fn<Int, Int>) + " " + (o isClassOf Fn<String, Int>) + " " + (o isClassOf Fn<String, String>);
}
print(describe(same<Int>()));
print(describe(same<String>()));
print(describe(new Maker<Int>().make()));
print(describe(new Texts().make()));
print(describe(new Texts().nested().apply(new Int(1))));
print(describe(new Texts().block().apply(new Int(1))));
print(new Texts().own(new Texts().make()) + " " + new Texts().own(new Maker<Int>().make()));
try {
    Object wrong = same<Int>();
    print(((Fn<String, String>) wrong).apply("x").getValue());
} catch (Exception e) {
    print(e.getMessage());
}

// Compiled code asks the same way, also in a function it is inlined into.
function isNum(Object o): bool { return o isClassOf Num; }
function <T> isFn(Object o): bool { return o isClassOf Fn<T, T>; }
function hot(Object[] all): int {
    int sum = 0;
    for (int i = 0; i < 6000; i++) {
        Object o = all[i % 3];
        if (isNum(o)) { sum += ((Num) o).run(1); }
        if (isFn<Int>(o)) { sum += 100; }
        if (isFn<String>(o)) { sum += 10000000; }
    }
    return sum;
}
print(hot([num, printer, same<Int>()]));
function made(int count): int {
    int sum = 0;
    for (int i = 0; i < count; i++) {
        int step = i;
        Object o = asNum(n -> n + step);
        sum += ((Num) o).run(i) % 3;
    }
    return sum;
}
print(made(3000));
