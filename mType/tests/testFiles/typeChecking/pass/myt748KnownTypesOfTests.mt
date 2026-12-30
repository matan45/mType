// MYT-748: what a test may name: every declared type, also one declared below,
// a type parameter in scope, Object, a Promise and primitives in an array.
import { Int } from "../../lib/primitives/Int.mt";
import { List } from "../../lib/interfaces/List.mt";
import { ArrayList } from "../../lib/collections/ArrayList.mt";

class Box<T> {
    public T v;
    public constructor(T v) { this.v = v; }
    public function holds(Object o): bool { return o isClassOf T || o isClassOf Box<T> || o isClassOf T[]; }
}
function <E> any(Object o): string {
    match (o) { case E[] a -> return "E[]"; case E e -> return "E"; default -> return "no"; }
}
function kind(Object o): string {
    match (o) {
        case Below b -> return "Below";
        case Named n -> return "Named";
        case List<Int> l -> return "List";
        case bool[][] g -> return "bool[][]";
        default -> return "" + (o isClassOf Object) + (o isClassOf Promise<Int>);
    }
}
interface Named { function name(): string; }
class Below { public constructor() { } }

print(kind(new Below()) + kind(new ArrayList<Int>()) + kind(new bool[1][1]) + kind(new int[1]));
print("" + new Box<Int>(new Int(1)).holds(new Int(2)) + new Box<Int>(new Int(1)).holds(new Below()));
print(any<Int>(new Int(1)) + any<Int>(new Int[1]) + any<Int>(new Below()));
