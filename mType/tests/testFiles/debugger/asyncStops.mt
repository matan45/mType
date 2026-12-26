import * from "../lib/exceptions/IllegalStateException.mt";
import * from "../lib/primitives/Int.mt";

function async work(int n): Promise<Int> {
    await delay(5);
    int twice = n * 2;
    return new Int(twice);
}

function async broken(): Promise<Int> {
    await delay(5);
    throw new IllegalStateException("async");
}

class Worker {
    public constructor() {
    }

    public function async run(int n): Promise<Int> {
        int before = n + 1;
        await delay(5);
        int after = before + 1;
        return new Int(after);
    }
}

function async main(): Promise<Int> {
    Int a = await work(1);
    try {
        Int b = await broken();
    } catch (IllegalStateException e) {
        print("caught");
    }
    return a;
}

Int result = await main();
print("end " + result.getValue());
