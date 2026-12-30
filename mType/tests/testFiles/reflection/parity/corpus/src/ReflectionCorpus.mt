// MYT-548: the corpus of the reflection parity suite. ReflectionDumper.mt
// prints its whole reflective surface; the suite compares the dump from
// source, from a .mtc and from a .mtcLib built from this folder. It imports
// nothing, so the library holds these types only, and every name starts
// with Rp. The kinds the story asks for: generic, interface, abstract,
// value, async, structural-equality, Lombok, annotated, overloaded and
// private-constructor classes. MYT-651: RpWorker's methods carry
// annotations (one leaving its defaults out), an annotated parameter,
// @Override and an async method (bytecode format v20). MYT-656:
// RpSquareCell extends the closed RpCell<RpSquare> (getGenericSuperclass).
// MYT-554: RpFamily is @Inherited (RpSquare sees RpBase's), RpDraft is
// SOURCE-only (stripped on every load path).

@Retention(RUNTIME)
annotation RpTag {
    string label;
    int weight = 1;
    float ratio = 0.5;
    bool enabled = true;
    string[] names;
    string? note = null;
}

@Retention(RUNTIME)
annotation RpMarker {
}

@Retention(RUNTIME)
annotation RpKind {
    Class kind;
}

@Inherited
@Retention(RUNTIME)
annotation RpFamily {
    string family = "rp";
}

@Retention(SOURCE)
annotation RpDraft {
}

interface RpNamed {
    function name(): string;
}

interface RpShape extends RpNamed {
    function area(): int;
}

interface RpContainer<T extends RpShape> extends RpNamed {
    function first(): T;
    function size(): int;
}

@RpTag(label = "base", weight = 2, names = ["a", "b"])
@RpKind(kind = RpSquare)
@RpFamily(family = "shapes")
@RpDraft
abstract class RpBase implements RpShape {
    protected int id;

    public constructor(int id) {
        this.id = id;
    }

    public abstract function area(): int;

    public function name(): string {
        return "base";
    }
}

class RpSquare extends RpBase {
    @RpTag(label = "side", ratio = 1.5, names = ["s"], note = "edge")
    public int side;

    @RpMarker
    public constructor(int id, @RpTag(label = "len", names = []) int side) : super(id) {
        this.side = side;
    }

    public function area(): int {
        return this.side * this.side;
    }

    @RpMarker
    public function name(): string {
        return "square";
    }
}

class RpBox<T extends RpShape> implements RpContainer<T> {
    public T item;
    public T? spare;
    public int[] counts;

    public constructor(T item) {
        this.item = item;
        this.spare = null;
        this.counts = new int[0];
    }

    public function first(): T {
        return this.item;
    }

    public function size(): int {
        return 1;
    }

    public function name(): string {
        return "box";
    }

    public function <U extends RpShape> swap(U other, @RpTag(label = "times", enabled = false, names = []) int times): RpBox<U> {
        return new RpBox<U>(other);
    }
}

value class RpVec {
    public int x;
    public int y;

    public constructor(int x, int y) {
        this.x = x;
        this.y = y;
    }

    public function sum(): int {
        return this.x + this.y;
    }
}

class RpDone {
    public int code;

    public constructor(int code) {
        this.code = code;
    }
}

// MYT-656: a closed generic superclass on every load path.
class RpCell<T extends RpShape> {
    public T content;

    public constructor(T content) {
        this.content = content;
    }
}

class RpSquareCell extends RpCell<RpSquare> {
    public constructor(RpSquare square) : super(square) {
    }
}

// MYT-651: the facts of interface methods on every load path.
interface RpWorker extends RpNamed {
    @RpTag(label = "work", names = [])
    function work(@RpTag(label = "count", names = []) int n, string plain): int;

    @RpMarker
    function async later(): Promise<RpDone>;

    @Override
    function name(): string;
}

class RpJob {
    public constructor() {
    }

    public function async run(): Promise<RpDone> {
        return new RpDone(0);
    }

    // MYT-653: a Promise parameter, reflected from every load path.
    public function async chain(Promise<RpDone> first): Promise<RpDone> {
        return await first;
    }

    public function label(): string {
        return "job";
    }
}

// Structural equality: equals/hashCode are synthesized (int fields only).
class RpPoint {
    public int x;
    public int y;

    public constructor(int x, int y) {
        this.x = x;
        this.y = y;
    }
}

@Data
@Builder
class RpPerson {
    private string name;
    private int age;
}

class RpOverloads {
    public constructor() {
    }

    public function pick(): string {
        return "none";
    }

    public function pick(int n): string {
        return "int";
    }

    public function pick(string s): string {
        return "string";
    }

    public function pick(int a, int b): string {
        return "two";
    }

    public static function pick(float f): string {
        return "static float";
    }
}

class RpSingleton {
    private static RpSingleton? instance = null;

    private constructor() {
    }

    public static function get(): RpSingleton {
        RpSingleton? current = RpSingleton::instance;
        if (current == null) {
            RpSingleton created = new RpSingleton();
            RpSingleton::instance = created;
            return created;
        }
        return current;
    }
}

// Constructor parameters of every shape: a type parameter, an array of one,
// a primitive array, a nullable class and a closed generic class.
class RpBag<T extends RpShape> {
    public T[] items;
    public RpDone? marker;

    public constructor(T first, T[] items, int[] counts, RpDone? marker, RpBox<RpSquare> box) {
        this.items = items;
        this.marker = marker;
    }
}

// MYT-548 AC4: constructed, written and invoked across the library boundary.
@RpTag(label = "holder", names = ["h"])
class RpHolder {
    public Object? payload;

    public constructor() {
        this.payload = null;
    }

    public function describe(): string {
        if (this.payload == null) {
            return "empty";
        }
        return "holds a payload";
    }
}

// Uses the synthesized members, so no build drops them.
class RpUse {
    public static function touch(): int {
        RpPoint a = new RpPoint(1, 2);
        int total = a.hashCode();
        if (a.equals(new RpPoint(1, 2))) {
            total = total + 1;
        }
        // MYT-652: Lombok members of RpPerson (declared in this imported file)
        // exist on every load path; the corpus could not call them before.
        RpPerson person = RpPerson::builder().name("rp").age(1).build();
        person.setAge(person.getAge() + 1);
        if (person.getName() == "rp") {
            total = total + person.getAge();
        }
        return total + RpSingleton::get().hashCode() * 0 + new RpVec(1, 2).sum();
    }
}
