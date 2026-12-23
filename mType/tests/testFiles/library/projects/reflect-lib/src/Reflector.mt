// MYT-538: library side of the cross-library reflection canaries
// (LibraryTestSuite, "MYT-549 ..."). The consumer is ../reflect-consumer.
import * from "../../../../lib/reflect/Class.mt";
import * from "../../../../lib/reflect/Method.mt";

class Reflector {
    // Invokes target.<method>() reflectively from code of this library.
    public static function invokeNoArgs(Object target, string cls, string method): Object {
        Object[] noArgs = new Object[0];
        return Class::forName(cls).getMethod(method, 0).invoke(target, noArgs);
    }
}

// MYT-721: the consumer's `new` names the constructor it chose.
class LibBase { }

class LibDerived extends LibBase { }

class LibChoice {
    public string ran;
    public constructor(LibBase? b) { this.ran = "base"; }
    public constructor(LibDerived d) { this.ran = "derived"; }
    public constructor(int i) { this.ran = "int " + i; }
}

class LibGreeter {
    public constructor() { }

    // Called by the host (LibraryTestSuite, "MYT-549 Resolved target after a
    // program index shift"). The consumer itself now builds LibGreeter with
    // `new`: a library class converts to Object in its compile (MYT-648).
    public static function create(): Object {
        return new LibGreeter();
    }

    public function greet(): string {
        return "lib greeter";
    }

    // MYT-549: a static method of the library, invoked from the main program.
    public static function shout(string text): string {
        return text + "!";
    }
}

// MYT-549: a constructor that is more than `this.f = p` runs its bytecode
// (the trivial-constructor fast path never looked the constructor up).
class LibCounter {
    public int count;

    public constructor(int start) {
        this.count = start + 1;
    }

    public function value(): int {
        return this.count;
    }
}

// MYT-549: a try/catch inside a method of the library, invoked from the main
// program: the handler is found in the library's program.
class LibThrower {
    public constructor() { }

    public function safeDivide(int a, int b): string {
        try {
            if (b == 0) {
                throw new IllegalArgumentException("divide by zero");
            }
            return "ok " + (a / b);
        } catch (IllegalArgumentException e) {
            return "caught " + e.getMessage();
        }
    }
}

// MYT-648: every kind of library class converts to Object in the consumer's
// compile (an abstract base, a generic class, a value class, a subclass).
abstract class LibShape {
    public int side;

    public constructor(int side) {
        this.side = side;
    }

    public abstract function area(): int;
}

class LibSquare extends LibShape {
    public constructor(int side) : super(side) { }

    public function area(): int {
        return this.side * this.side;
    }
}

class LibBox<T> {
    public T item;

    public constructor(T item) {
        this.item = item;
    }

    public function get(): T {
        return this.item;
    }
}

value class LibPoint {
    public int x;
    public int y;

    public constructor(int x, int y) {
        this.x = x;
        this.y = y;
    }
}

// MYT-726: parents of classes of the consumer: fields without a generated
// equals (string), with one (int), and with a declared one.
class LibText {
    public string text;
    public constructor(string text) { this.text = text; }
}

class LibTag {
    public int id;
    public constructor(int id) { this.id = id; }
}

class LibRule {
    public string rule;
    public constructor(string rule) { this.rule = rule; }
    public function equals(Object other): bool { return true; }
    public function hashCode(): int { return 7; }
}

// MYT-724: an Object parameter of the library takes a promise of the consumer.
class LibDescriber {
    public static function describe(Object o): string { return o.toString() + " " + o.equals(o); }
}

class LibChild extends LibGreeter {
    public constructor() : super() { }
}
