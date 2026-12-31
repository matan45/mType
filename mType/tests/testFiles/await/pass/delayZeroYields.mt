// `await delay(0)` lets everything run that is ready already, once.

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";

class Turns {
    public string order = "";

    public constructor() { }

    public function async take(String name): Promise<Int> {
        for (int i = 0; i < 3; i++) {
            this.order = this.order + name.getValue() + i + " ";
            await delay(0);
        }
        return new Int(3);
    }

    // The task goes on by itself after its first wait.
    public function start(string name): Promise<Int> {
        Object?[] arguments = [new String(name)];
        return (Promise<Int>) this.getClass().getMethod("take", 1).invoke(this, arguments);
    }
}

Turns turns = new Turns();
Promise<Int> a = turns.start("a");
Promise<Int> b = turns.start("b");
await a;
await b;
print(turns.order);
