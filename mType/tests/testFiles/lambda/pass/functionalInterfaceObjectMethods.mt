// Object's methods redeclared by an interface do not count: every value has
// them, so the interface still has one method for a lambda (as in Java).
interface Op {
    function equals(Object other): bool;
    function run(int a): int;
    function toString(): string;
    function hashCode(): int;
}

interface Text {
    function toString(): string;
}

class Twice implements Op {
    public function equals(Object other): bool {
        return other isClassOf Twice;
    }

    public function run(int a): int {
        return a * 2;
    }

    public function toString(): string {
        return "twice";
    }

    public function hashCode(): int {
        return 2;
    }
}

class Runner<T extends Op> {
    private T op;

    constructor(T op) {
        this.op = op;
    }

    public function describe(): string {
        return this.op.run(10) + " " + this.op.equals(this.op) + " " + this.op.toString();
    }
}

function apply(Op op, int value): int {
    return op.run(value);
}

function make(): Op {
    return a -> a + 100;
}

function hot(Op op): int {
    int total = 0;
    for (int i = 0; i < 3000; i++) {
        if (op.equals(op) && op.hashCode() == op.hashCode()) {
            total = total + op.run(1);
        }
    }
    return total;
}

Op plus = a -> a + 1;
Op other = a -> a + 2;
print(plus.run(1));
print(apply(a -> a * 3, 4));
print(make().run(1));
print(plus.equals(plus));
print(plus.equals(other));
print(plus.toString());
print(plus.hashCode() == plus.hashCode());

Op twice = new Twice();
print(twice.run(4));
print(twice.equals(new Twice()));
print(twice.equals(plus));
print(twice.toString());
print(twice.hashCode());

print(new Runner<Op>(plus).describe());
print(new Runner<Op>(twice).describe());
print(hot(plus));
print(hot(twice));

// The only method of an interface is its method, whatever its name.
Text text = () -> "from the lambda";
print(text.toString());
