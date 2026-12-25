// MYT-719: classes of this program that extend, implement or are annotated
// with types of a library (LibraryTestSuite_MainExtendsLib.cpp calls each
// static method of App; the exe runs them all).
import lib "ExtendLib";
import lib "ExtendBase";

class MainCounter extends LibCounter {
    public int extra;

    public constructor(int start) : super(start) {
        this.extra = 100;
    }
}

class GrandCounter extends MainCounter {
    public int own;

    public constructor(int start) : super(start) {
        this.own = 7;
    }
}

// A copy-only constructor: it must still run LibDefaults' initializers.
class MainDefaults extends LibDefaults {
    public int d;

    public constructor(int d) {
        this.d = d;
    }

    public function total(): int {
        return this.a + this.c + this.d;
    }
}

class Doubler extends LibTemplate {
    public constructor() : super() { }

    @Override
    public function step(int value): int {
        return value * 2;
    }
}

class Apple {
    public int weight;

    public constructor(int weight) {
        this.weight = weight;
    }
}

class AppleBag extends LibCountingBag<Square, Apple> {
    @Override
    public function put(Apple x): string { return "apple " + x.weight; }

    @Override
    public function put(Apple[] xs, int start): string { return "apples " + start; }

    @Override
    public function put(Apple? x, string note): string { return x == null ? note : "maybe"; }
}

class AppleHolder extends LibHolder<Apple> {
    public constructor(Apple a) : super(a) { }

    public function weight(): int {
        return item.weight;
    }
}

class MainCells extends LibCells {
    public constructor() : super() { }

    public function go(): string {
        super.cell.x = 3;
        string cells = "" + cell.bump(cell.y = 4) + " " + super.cell.bump(1);
        Object apple = new Apple(1);
        return cells + " " + super.holds<Apple>(apple) + " " + super.holds<Square>(apple) + " " + (apple isClassOf LibCell);
    }
}

class MainError extends LibError {
    public constructor(string message) : super(message) { }
}

class MainRunner extends LibRunner {
    public constructor(int k) : super(k) { }

    public function scaled(int by): int {
        return this.run(v -> v * by + this.k);
    }
}

@LibTag
class Square implements LibShape {
    public int side;

    public constructor(int side) {
        this.side = side;
    }

    @Override
    public function area(): int {
        return this.side * this.side;
    }

    @Throw([LibError])
    @LibTag(name = "failing")
    public function fail(): int {
        throw new LibError("failed");
    }
}

class MainNode extends LibNode {
    public int z;

    public constructor(int z) : super(z + 1) {
        this.z = z;
    }

    @Override
    public function id(): string {
        return "C" + this.z + super.id();
    }
}

// Outside a class: `print` is an overload lookup among the registered functions,
// which a linked library must not take part in with its own list of natives.
function report(string line): void {
    print(line);
}

@EntryPoint
class App {
    public static function main(string[] args): void {
        App::fields();
        App::defaults();
        App::methods();
        App::abstractParent();
        App::genericParent();
        App::exceptions();
        App::statics();
        App::reflection();
        App::conversions();
        App::lambdas();
        App::annotations();
        App::libraryOnLibrary();
        App::openCasts();
        App::abstractOverloads();
        App::cells();
        App::hotLoop();
    }

    public static function abstractOverloads(): void {
        LibBag<Apple> bag = new AppleBag();
        print("overloads: " + bag.put(new Apple(3)) + ", " + bag.put(4) + ", " + bag.put(new Apple[1], 0) + ", "
            + bag.put(null, "none"));
    }

    public static function cells(): void {
        print("cells: " + new MainCells().go());
    }

    public static function openCasts(): void {
        LibHolder<Apple> holder = new LibHolder<Apple>(new Apple(1));
        print("openCasts: " + LibCasts::isHolderOf<Apple>(holder) + " " + LibCasts::isHolderOf<Square>(holder));
    }

    public static function fields(): void {
        MainCounter m = new MainCounter(5);
        GrandCounter g = new GrandCounter(9);
        g.count = g.count + 1;
        print("fields: " + m.count + " " + m.extra + " / " + g.count + " " + g.extra + " " + g.own);
    }

    public static function defaults(): void {
        MainDefaults d = new MainDefaults(10);
        print("defaults: " + d.a + " " + d.b + " " + d.d + " " + d.sum() + " " + d.total());
    }

    public static function methods(): void {
        GrandCounter g = new GrandCounter(1);
        g.bump();
        g.bump();
        report("methods: " + g.value());
    }

    public static function abstractParent(): void {
        LibTemplate t = new Doubler();
        print("abstract: " + t.run(3));
    }

    public static function genericParent(): void {
        AppleHolder h = new AppleHolder(new Apple(12));
        print("generic: " + h.weight() + " " + h.get().weight);
    }

    public static function exceptions(): void {
        try {
            throw new MainError("one");
        } catch (LibError e) {
            print("exceptions: LibError " + e.getMessage());
        }
        try {
            throw new MainError("two");
        } catch (Exception e) {
            print("exceptions: Exception " + e.getMessage());
        }
    }

    public static function statics(): void {
        int before = LibCounter::made;
        new GrandCounter(1);
        print("statics: " + MainCounter::shout("hey") + " " + (LibCounter::made - before));
    }

    public static function reflection(): void {
        Class? parent = Class::forName("GrandCounter").getSuperclass();
        string chain = "";
        while (parent != null) {
            chain = chain + parent.getName() + " ";
            parent = parent.getSuperclass();
        }
        print("reflection: " + chain);
    }

    public static function conversions(): void {
        Object o = new GrandCounter(3);
        LibCounter c = (LibCounter) o;
        print("conversions: " + (o isClassOf LibCounter) + " " + (o isClassOf LibDefaults) + " " + c.value());
    }

    public static function lambdas(): void {
        MainRunner r = new MainRunner(5);
        LibFn add = r.adder();
        print("lambdas: " + r.scaled(3) + " " + add.apply(1));
    }

    public static function annotations(): void {
        LibShape s = new Square(4);
        string caught = "";
        try {
            new Square(1).fail();
        } catch (LibError e) {
            caught = e.getMessage();
        }
        Class square = Class::forName("Square");
        print("annotations: " + s.area() + " " + caught + " " + App::tagName(square.getAnnotation("LibTag"))
            + " " + App::tagName(square.getMethod("fail", 0).getAnnotation("LibTag")));
    }

    private static function tagName(Annotation? tag): string {
        if (tag == null) {
            return "none";
        }
        return tag.getString("name");
    }

    public static function libraryOnLibrary(): void {
        BaseNode n = new MainNode(5);
        MainNode m = new MainNode(2);
        print("libraryOnLibrary: " + n.id() + " " + m.x + m.y + m.z);
    }

    // Not in main: run against ../extend-lib-base-v2, which has no BaseNode.x.
    public static function readBaseField(): void {
        MainNode m = new MainNode(2);
        print("read " + m.x);
    }

    public static function storeBaseField(): void {
        MainNode m = new MainNode(2);
        m.x = 9;
        print("stored");
    }

    public static function hotLoop(): void {
        GrandCounter g = new GrandCounter(0);
        AppleHolder h = new AppleHolder(new Apple(2));
        LibTemplate t = new Doubler();
        int total = 0;
        for (int i = 0; i < 20000; i++) {
            g.bump();
            MainDefaults d = new MainDefaults(i);
            total = total + h.weight() + t.run(1) + d.total() - i;
        }
        print("hotLoop: " + g.count + " " + g.value() + " " + g.extra + " " + total);
    }
}
