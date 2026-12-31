// The value of blockOn has the type that the promise names, through the type
// parameters of a class and of a method.

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Task<T> {
    private Promise<T> work;

    public constructor(Promise<T> work) {
        this.work = work;
    }

    public function result(): T {
        return blockOn(this.work);
    }

    public function <R> also(Promise<R> other): R {
        return blockOn(other);
    }
}

function <T> resultOr(Promise<T?> promise, T other): T {
    T? value = blockOn(promise);
    if (value == null) {
        return other;
    }
    return value;
}

function async one(): Promise<Int> {
    await delay(1);
    return new Int(1);
}

function async text(): Promise<String> {
    return new String("text");
}

function async nothing(): Promise<Int?> {
    return null;
}

Task<Int> task = new Task<Int>(one());
int number = task.result();
print(number + 1);
String s = task.also(text());
print(s.length());
print(resultOr(nothing(), new Int(9)));
print(new Task<String>(text()).also(one()));
