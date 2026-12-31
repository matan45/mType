// A task that blockOn runs during its wait may call blockOn itself.

import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";

class Nest {
    public constructor() { }

    public function async level(Int n, Int last): Promise<Int> {
        await delay(0);
        print("start " + n);
        if (n == last) {
            return new Int(0);
        }
        int below = blockOn(this.start(n + 1, last));
        print("end " + n);
        return new Int(below + 1);
    }

    public function start(int n, Int last): Promise<Int> {
        Object?[] arguments = [new Int(n), last];
        return (Promise<Int>) this.getClass().getMethod("level", 2).invoke(this, arguments);
    }
}

print(blockOn(new Nest().start(1, new Int(5))));
