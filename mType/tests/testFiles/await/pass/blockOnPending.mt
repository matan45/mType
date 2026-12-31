// blockOn waits for a promise that is still pending. Everything that is ready
// runs meanwhile, on the way that the call had taken already.

import * from "../../lib/primitives/Int.mt";

function async later(int ms, int value): Promise<Int> {
    await delay(ms);
    return new Int(value);
}

class Loader {
    public Int first = blockOn(later(1, 1));
    public Int second;

    public constructor() {
        this.second = blockOn(later(1, 2));
    }

    public static function third(): Int {
        return blockOn(later(1, 3));
    }
}

function waitTwice(): int {
    int a = blockOn(later(2, 10));
    int b = blockOn(later(1, 20));
    return a * 100 + b;
}

Loader loader = new Loader();
print(loader.first + " " + loader.second + " " + Loader::third());
print(waitTwice());

// Two waits in one expression, the operands of the first one kept.
print("sum " + (blockOn(later(1, 1)) + blockOn(later(1, 2)) * 10));

// A timer that ends during another wait is settled when its turn comes.
Promise<void> early = delay(1);
Promise<void> late = delay(15);
blockOn(late);
blockOn(early);
print("both");

// Promises that settle in another order than they are waited for.
Promise<Int>[] all = [later(3, 7), later(1, 8), later(2, 9)];
int total = 0;
for (Promise<Int> one : all) {
    total = total + blockOn(one);
}
print(total);

// In a method that the text conversion of the VM calls.
class Label {
    public constructor() { }

    @Override
    public function toString(): string {
        return "label " + blockOn(later(1, 6));
    }
}
print(new Label());
print("" + new Label() + "!");

// In a finally block, and with a value on its way out.
function leave(): int {
    try {
        return blockOn(later(1, 4));
    } finally {
        print("finally " + blockOn(later(1, 5)));
    }
}
print(leave());
