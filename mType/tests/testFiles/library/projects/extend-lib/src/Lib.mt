// MYT-719: library classes that classes of ../extend-consumer extend.
import lib "ExtendBase";
import * from "../../../../lib/exceptions/Exception.mt";
import * from "../../../../lib/reflect/Class.mt";

annotation LibTag {
    string name = "default";
}

class LibError extends Exception {
    public constructor(string message) : super(message) { }
}

interface LibShape {
    function area(): int;
}

interface LibFn {
    function apply(int v): int;
}

class LibCounter {
    public static int made = 0;
    public int count;

    public constructor(int start) {
        this.count = start;
        LibCounter::made = LibCounter::made + 1;
    }

    public function value(): int {
        return this.count;
    }

    public function bump(): void {
        this.count = this.count + 1;
    }

    public static function shout(string text): string {
        return text + "!";
    }
}

// Every field has an initializer; the constructor takes nothing.
class LibDefaults {
    public int a = 3;
    public string b = "b";
    protected int c = 4;

    public constructor() { }

    public function sum(): int {
        return this.a + this.c;
    }
}

abstract class LibTemplate {
    public int rounds = 2;

    public constructor() { }

    public abstract function step(int value): int;

    public function run(int start): int {
        int value = start;
        for (int i = 0; i < this.rounds; i++) {
            value = this.step(value);
        }
        return value;
    }
}

// MYT-742: overloads that a class of the program implements one by one.
abstract class LibBag<T> {
    public abstract function put(T x): string;
    public abstract function put(int x): string;
    public abstract function put(T[] xs, int start): string;
    public abstract function put(T? x, string note): string;
}

abstract class LibCountingBag<K, V> extends LibBag<V> {
    @Override
    public function put(int x): string { return "count " + x; }
}

class LibHolder<T> {
    public T item;

    public constructor(T item) {
        this.item = item;
    }

    public function get(): T {
        return this.item;
    }
}

// MYT-741: casts to types that name the library's own type parameter.
class LibCasts {
    public static function <T> isHolderOf(Object o): bool {
        try {
            LibHolder<T> holder = (LibHolder<T>) o;
            return true;
        } catch (Exception e) {
            return false;
        }
    }
}

// MYT-747: a value object in a field that a class of the program reaches
// through super. MYT-753: a generic method that it calls there.
value class LibCell {
    public int x;
    public int y;

    public constructor(int x, int y) {
        this.x = x;
        this.y = y;
    }

    public function bump(int n): int {
        this.x = this.x + n;
        return this.x * 100 + this.y;
    }
}

class LibCells {
    public LibCell cell = new LibCell(1, 0);

    public constructor() { }

    public function <R> holds(Object o): bool {
        return o isClassOf R;
    }
}

class LibRunner {
    public int k;

    public constructor(int k) {
        this.k = k;
    }

    public function run(LibFn f): int {
        return f.apply(this.k);
    }

    public function adder(): LibFn {
        return v -> v + this.k;
    }
}

class LibNode extends BaseNode {
    public int y;

    public constructor(int y) : super() {
        this.y = y;
    }

    @Override
    public function id(): string {
        return "B" + this.y + super.id();
    }
}
