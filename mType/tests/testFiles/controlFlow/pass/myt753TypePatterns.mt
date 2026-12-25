// MYT-753: a type pattern takes every type that isClassOf takes.
import { Int } from "../../lib/primitives/Int.mt";
import { String } from "../../lib/primitives/String.mt";
import { ArrayList } from "../../lib/collections/ArrayList.mt";
import { List } from "../../lib/interfaces/List.mt";
class Box<T> { public T v; public constructor(T v) { this.v = v; } }
class G<T> {
    public constructor() { }
    public function t(Object o): string {
        match (o) { case T[] a -> return "T[]" + a.length; case Box<T> b -> return "Box<T>"; case T v -> return "T"; default -> return "no"; }
    }
}
function kind(Object? o): string {
  match (o) {
    case null -> return "null";
    case int[] r -> { r[0] = r[0] + 1; return "int[" + r.length + "] " + r[0]; }
    case int[][] g -> return "int[][] " + g[1][0];
    case Int[] b -> return "Int[" + b.length + "] " + (b[0] + 1);
    case string[] s -> return "string[] " + s[0];
    case Box<Int> i -> return "Box<Int> " + (i.v + 1);
    case Box<String> t -> return "Box<String> " + t.v;
    case Box<Box<Int>> n -> return "Box<Box<Int>> " + n.v.v;
    case Box<Int>[] a -> return "Box<Int>[] " + a.length;
    case List<Int> l -> return "List<Int> " + l.get(0);
    case Box raw -> return "Box";
    case Int k -> return "Int " + (k + 1);
    default -> return "other";
  }
}
int[][] grid = new int[2][2]; ArrayList<Int> list = new ArrayList<Int>(); list.add(7); ArrayList<String> names = new ArrayList<String>(); names.add("x");
int[] ints = [4, 5];
for (int i = 0; i < 6; i++) {
  string all = kind(null) + ";" + kind(ints) + ";" + kind(grid) + ";" + kind([new Int(1)]) + ";" + kind(["a"]) + ";" + kind(new Box<Int>(1)) + ";" + kind(new Box<String>("q"))
    + ";" + kind(new Box<Box<Int>>(new Box<Int>(3))) + ";" + kind(new Box<Int>[3]) + ";" + kind(list) + ";" + kind(names) + ";" + kind(new Box<Object>(new Int(1))) + ";" + kind(new Int(5));
  if (i == 0 || i == 5) { print(all); }
}
G<Int> g = new G<Int>();
Int[] ia = [1, 2];
print(g.t(ia) + g.t(new Box<Int>(1)) + g.t(new Int(1)) + g.t(new Box<String>("a")) + g.t(["a"]));
int LIMIT = 3;
bool A = true;
int b = 3;
int c = 4;
match (b) { case (LIMIT) -> print("paren"); default -> print("n"); }
match (b) { case A ? b : c -> print("conditional"); default -> print("n"); }
match (b) { case LIMIT < c ? 3 : 4 -> print("less"); default -> print("n"); }
