// MYT-545: source of the .mtc / .mtcLib format v19 tests
// (tests/suites/LibraryTestSuite_FormatV19.cpp). Each declaration carries a
// fact compiled metadata used to lose; the tests compare the definitions
// registered from this source with the ones loaded from its .mtc and with a
// library's stubs, and call probe() from both.

annotation Tagged {
    string label = "x";
}

class Base {
    public int id;
    public string kind = "base";
    public constructor(int id) : super() { this.id = id; }
    public function describe(): string { return this.kind + " " + this.id; }
}

interface Measured {
    function size(): int;
}

// An annotated interface, a bounded type parameter, a bounded generic method.
@Tagged(label = "shape")
interface Shape<S extends Measured> {
    function area(): int;
    function <U extends Base> tagWith(U item): U;
}

// A file-local class.
private class Secret {
    public int code = 7;
}

// A bounded type parameter and a protected constructor.
class Ranked<T extends Measured> {
    public int rank;
    protected constructor(int rank) : super() { this.rank = rank; }
    public static function first(): int { return 1; }
}

// An async method, a bounded generic method, members inherited from Base.
class Job extends Base {
    public constructor(int id) : super(id) { }
    public function async run(): Promise<Base> { return this; }
    public function <U extends Base> pick(U item): U { return item; }
}

// All-int fields: the compiler synthesizes equals and hashCode.
class Pair {
    public int a;
    public int b;
    public constructor(int a, int b) : super() { this.a = a; this.b = b; }
}

// MYT-752: a function's bounds.
function <U extends Base, V> chosen(U item, V other): U { return item; }

function probe(): int {
    Job job = new Job(3);
    Base chosen = job.pick<Base>(new Base(4));
    int result = chosen.id * 10 + job.id;
    if (new Pair(1, 2).equals(new Pair(1, 2))) { result = result + 100; }
    if (job.describe() == "base 3") { result = result + 1000; }
    return result + Ranked::first() * 10000;
}
