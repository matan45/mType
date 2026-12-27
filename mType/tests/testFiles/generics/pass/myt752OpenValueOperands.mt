import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/stream/Stream.mt";
// MYT-752: a value of a type that nothing binds, beside a primitive or the box
// of one, as a condition, and in a switch: it is compared as what it holds.

interface Service { function <A, B> convert(A item, Function<A, B> how): B; }
class Converts implements Service {
    public constructor() { }
    public function <A, B> convert(A item, Function<A, B> how): B { return how.apply(item); }
}
Service service = new Converts();
Int one = new Int(1);
Float half = new Float(0.5);
Bool yes = new Bool(true);
String word = new String("word");

print(service.convert(one, x -> x) == 1);
print(1 == service.convert(one, x -> x));
print(service.convert(one, x -> x) != 1);
print(service.convert(one, x -> x + 1) == 2);
print(service.convert(one, x -> x) == one);
print(service.convert(one, x -> x + 0) == one);
print(one != service.convert(one, x -> x + 0));
print(service.convert(half, x -> x) == 0.5);
print(service.convert(yes, x -> x) == true);
print(service.convert(word, x -> x) == "word");
print("word" == service.convert(word, x -> x + ""));
print(service.convert(word, x -> x + "") == word);
print(service.convert(1, x -> x) == 1.0);
// Null is no number, and no error in a comparison.
Int? none = null;
print(service.convert(one, x -> none) == 1);
print(service.convert(one, x -> none) != 1);
print(service.convert(one, x -> x) == none);
print(service.convert(one, x -> none) == none);
print(service.convert(one, x -> x) == null);

print(service.convert(one, x -> x) < 2);
print(2 >= service.convert(one, x -> x));
print(service.convert(half, x -> x) > 0.25);
print(service.convert(new Int(7), x -> x) - 2);
print(2 * service.convert(new Int(7), x -> x));
print(service.convert(new Int(7), x -> x) / 2);
print(service.convert(new Int(7), x -> x) % 4);
print(service.convert(1, x -> x + 1) * 1.5);
print(service.convert(new Int(7), x -> x) & 3);
print(8 | service.convert(new Int(7), x -> x));
print(service.convert(new Int(7), x -> x) << 1);
print(~service.convert(new Int(7), x -> x));
// `+` may join texts, so it takes the value as it is.
print(service.convert(one, x -> x) + 1);
print(service.convert(one, x -> "x" + x) + 1);
print("v" + service.convert(one, x -> x));
print($"v{service.convert(one, x -> x)}");

if (service.convert(yes, x -> x)) { print("if"); }
if (!service.convert(new Bool(false), x -> x)) { print("not"); }
print(service.convert(yes, x -> x) && one == 1);
print(one == 2 || service.convert(new Bool(false), x -> x));
print(service.convert(yes, x -> x) ? "then" : "else");
int rounds = 0;
while (service.convert(rounds, x -> x < 3)) { rounds++; }
do { rounds++; } while (service.convert(new Int(rounds), x -> new Bool(x < 6)));
for (; service.convert(rounds, x -> x < 8); rounds++) { }
print(rounds);

function kind(Int number): string {
    switch (service.convert(number, x -> x)) {
        case 1: return "one";
        case 2: return "two";
        case null: return "null";
        default: return "many";
    }
}
print(kind(one) + kind(new Int(2)) + kind(new Int(3)));
switch (service.convert(one, x -> none)) {
    case 1: print("one"); break;
    case null: print("null"); break;
    default: print("other");
}
switch (service.convert(word, x -> x)) {
    case "other": print("other"); break;
    case "word": print("word"); break;
}
switch (one) {
    case 0: print("zero"); break;
    case service.convert(one, x -> x + 0): print("label"); break;
}
match (service.convert(new Int(2), x -> x)) {
    case 1 -> print("one");
    case 2 -> print("two");
    default -> print("other");
}
match (service.convert(half, x -> x)) {
    case 0.5 -> print("half");
    default -> print("other");
}
