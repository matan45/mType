import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/exceptions/ClassCastException.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/stream/Stream.mt";
// MYT-752: a value that is no int, no Int either, does not go into an int: it
// is the ClassCastException of a cast, and nothing is converted.

interface Service { function <A, B> convert(A item, Function<A, B> how): B; }
class Converts implements Service {
    public constructor() { }
    public function <A, B> convert(A item, Function<A, B> how): B { return how.apply(item); }
}
Service service = new Converts();
Int one = new Int(1);
Float half = new Float(0.5);
String word = new String("word");
class Dog { public constructor() { } }
Dog dog = new Dog();
Int? none = null;
interface Task { function run(): void; }
function attempt(string what, Task task): void {
    try {
        task.run();
        print(what + ": no error");
    } catch (ClassCastException e) {
        print(what + ": " + e.getMessage());
    }
}
function asInt(): int { return service.convert(dog, x -> x); }
function take(int value): void { print("taken " + value); }
class Holder { public int value = 0; public float part = 1.5; public string text = ""; public constructor() { } }
Holder holder = new Holder();
string[] names = ["a", "b"];

attempt("declaration", () -> { int i = service.convert(dog, x -> x); });
attempt("null", () -> { int i = service.convert(one, x -> none); });
attempt("text", () -> { int i = service.convert(one, x -> "12"); });
attempt("String", () -> { int i = service.convert(word, x -> x); });
attempt("float", () -> { int i = service.convert(half, x -> x * 2.0); });
attempt("Int as float", () -> { float f = service.convert(one, x -> x); });
attempt("int as bool", () -> { bool b = service.convert(1, x -> x); });
attempt("int as string", () -> { string s = service.convert(1, x -> x); });
attempt("array", () -> { int i = service.convert(names, x -> x); });
attempt("return", () -> { int i = asInt(); });
attempt("argument", () -> take(service.convert(dog, x -> x)));
attempt("field", () -> { holder.value = service.convert(dog, x -> x); });
attempt("string field", () -> { holder.text = service.convert(dog, x -> x); });
attempt("element", () -> { int[] all = new int[1]; all[0] = service.convert(dog, x -> x); });
attempt("literal", () -> { int[] all = [service.convert(dog, x -> x)]; });
attempt("index", () -> print(names[service.convert(dog, x -> x)]));
attempt("size", () -> { int[] all = new int[service.convert(dog, x -> x)]; });
attempt("condition", () -> { if (service.convert(dog, x -> x)) { print("a dog"); } });
attempt("null condition", () -> { if (service.convert(one, x -> null)) { print("null"); } });
attempt("not", () -> print(!service.convert(dog, x -> x)));
attempt("and", () -> print(service.convert(dog, x -> x) && one == 1));
attempt("==", () -> print(service.convert(dog, x -> x) == 1));
attempt("!=", () -> print("a" != service.convert(1, x -> x)));
attempt("<", () -> print(service.convert(dog, x -> x) < 1));
attempt("-", () -> print(service.convert(word, x -> x) - 1));
attempt("sum", () -> { int i = 1 + service.convert(one, x -> "x"); });
attempt("+=", () -> { int i = 1; i += service.convert(one, x -> "x"); });
attempt("float sum", () -> { float f = 1.5 + service.convert(one, x -> "x"); });
attempt("float +=", () -> { holder.part += service.convert(dog, x -> x); });
attempt("switch", () -> { switch (service.convert(dog, x -> x)) { case 1: print("1"); break; default: print("other"); } });
attempt("string switch", () -> { switch (service.convert(one, x -> x)) { case "1": print("1"); break; default: print("other"); } });
List<Int> numbers = new ArrayList<Int>();
numbers.add(4);
attempt("stream", () -> print(numbers.stream().map(x -> dog).filter(y -> y == 4).count()));
attempt("predicate", () -> print(numbers.stream().map(x -> x).filter(y -> y).count()));
