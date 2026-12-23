// Declarations the alias tests import under other names.
import * from "../../../lib/exceptions/Exception.mt";

public interface Measured {
    function size(): int;
}

public class Box<T> implements Measured {
    public static int made = 0;
    public T item;

    public constructor(T item) {
        this.item = item;
        Box::made = Box::made + 1;
    }

    public function size(): int {
        return 1;
    }

    public static function count(): int {
        return Box::made;
    }

    public static function <R> wrap(R value): Box<R> {
        return new Box<R>(value);
    }
}

public class ShapeError extends Exception {
    public constructor(string message) : super(message) { }
}

public function twice(int x): int {
    return x * 2;
}

public function twice(string s): string {
    return s + s;
}

public function thrice(int x): int {
    return x * 3;
}

public function <T> first(T[] items): T {
    return items[0];
}

public function maybe(bool some): ShapeError? {
    if (some) {
        return new ShapeError("some");
    }
    return null;
}
