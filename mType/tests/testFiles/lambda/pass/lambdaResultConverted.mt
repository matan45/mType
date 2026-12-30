import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/String.mt";

// The result of a lambda is converted like any return value: a box is unboxed
// for a primitive, a primitive is boxed, an int is widened to float.
interface Reader { function read(string s): string; }
interface Number { function num(int n): float; }
interface Fn<A, B> { function ap(A a): B; }
interface Action { function run(int n): void; }
interface ReaderMaker { function make(): Reader; }

class Holder {
    public Reader reader;
    public constructor(Reader reader) { this.reader = reader; }
    public function change(): void { this.reader = x -> new String("changed " + x); }
}

function use(Reader r): string {
    string s = r.read("a");
    return s + "!";
}
function makeReader(): Reader { return x -> new String("made " + x); }
function <A, B> apply(Fn<A, B> f, A a): B { return f.ap(a); }

Reader r = x -> new String(x);
print(r.read("x") == "x");
r = x -> { if (x == "q") { return new String("Q"); } return x; };
print(r.read("q") + r.read("z"));
r = x -> x == "a" ? new String("A") : new String("B");
print(r.read("a") + r.read("b"));
r = x -> { try { return new String("t" + x); } finally { print("finally"); } };
print(r.read("1") + "!");

Number n = x -> x;
print(n.num(3) / 2.0);
n = x -> new Float(1.5);
print(n.num(3) + 1.0);
n = x -> { return 3; };
print(n.num(1) / 2);

Fn<Int, Int> plus = a -> a.getValue() + 1;
print(plus.ap(new Int(3)).getValue());
Fn<Int, int[]> list = a -> [1, 2];
print(list.ap(new Int(3)).length);
Fn<Int, String> nested = x -> apply(y -> new String(y.getValue() + "h"), new String("" + x.getValue()));
print(nested.ap(new Int(4)).getValue());

// null is a result where the return type is nullable.
Fn<Int, String?> none = a -> null;
print(none.ap(new Int(1)) == null);
interface Applicator<A, B> { function run(Fn<A, B> f, A a): B; }
Applicator<Int, String> higher = (f, a) -> f.ap(a);
print(higher.run(nested, new Int(5)).getValue());

// Everywhere a lambda can stand, not only in a declaration.
print(use(x -> new String("argument " + x)));
print(makeReader().read("b") + "!");
Holder h = new Holder(x -> new String("constructor " + x));
print(h.reader.read("c") + "!");
h.change();
print(h.reader.read("d") + "!");
Reader[] readers = [x -> new String("element " + x)];
print(readers[0].read("e") + "!");
readers[0] = x -> new String("stored " + x);
print(readers[0].read("f") + "!");
ReaderMaker maker = () -> { return x -> new String("inner " + x); };
print(maker.make().read("g") + "!");

// The value of a void method's lambda is dropped.
Action action = x -> x + 1;
action.run(1);
print("done");
