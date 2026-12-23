// F1: an import alias is replaced by the imported name while the file is
// parsed, so casts, isClassOf and every other use of the type work, also
// from a .mtc, where nothing knows the alias.
import { Box as Crate, Measured as Sized, ShapeError as Oops } from "shapes.mt";
import { Int as N } from "../../../lib/primitives/Int.mt";
import * from "../../../lib/reflect/Class.mt";

annotation Tag {
    Class kind;
}

class Mine implements Sized {
    public constructor() { }
    public function size(): int { return 11; }
}

@Tag(kind = Oops)
class Big<K extends Sized> extends Crate<K> {
    private Crate<K>? next = null;

    public constructor(K item) : super(item) { }

    public function link(Crate<K> other): Crate<K> {
        this.next = other;
        return other;
    }

    public function hasNext(): bool { return this.next != null; }
}

function measure(Sized s): int { return s.size(); }

function kind(Object o): string {
    string name = "";
    match (o) {
        case Oops e -> name = "oops " + e.getMessage();
        case Crate c -> name = "crate";
        default -> name = "other";
    }
    return name;
}

function main(): void {
    Crate<N> c = new Crate<N>(new N(5));
    print(c.item);
    print(Crate::made);
    Crate::made = 7;
    print(Crate::count());
    print(Crate::wrap<N>(new N(6)).item);
    print(measure(new Mine()));

    Object o = c;
    print(o isClassOf Crate);
    print(o isClassOf Sized);
    print(o isClassOf Oops);
    Crate<N> back = (Crate<N>) o;
    print(back.item);
    print(((Sized) o).size());

    Crate<N>[] row = new Crate<N>[2];
    row[1] = back;
    print(row[1].item);
    Crate<N>[] list = [back];
    for (Crate<N> each : list) {
        print(each.item);
    }

    Big<Mine> big = new Big<Mine>(new Mine());
    print(big.link(big).item.size());
    print(big.hasNext());
    Class? parent = big.getClass().getSuperclass();
    if (parent != null) {
        print(parent.getName());
    }

    try {
        throw new Oops("thrown");
    } catch (Oops e) {
        print("caught " + e.getMessage());
    }
    print(kind(new Oops("m")));
    print(kind(c));
    print(kind(new Mine()));
    print($"size {new Crate<N>(new N(1)).size()}");

    int sum = 0;
    for (int i = 0; i < 20000; i++) {
        Object x = new Crate<N>(new N(i % 3));
        if (x isClassOf Crate) {
            sum = sum + ((Crate<N>) x).item.getValue();
        }
    }
    print(sum);
}
main();
