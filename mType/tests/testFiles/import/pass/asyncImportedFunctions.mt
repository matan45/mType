// The library of asyncImportedFunctionsWait.mt, no test of its own.
import { Int } from "../../lib/primitives/Int.mt";

class Counter {
    public int total = 0;
    public function async countTwice(string name): Promise<Int> {
        print(name + " starts");
        await delay(5);
        this.total = this.total + 1;
        print(name + " once");
        await delay(40);
        this.total = this.total + 1;
        print(name + " twice");
        return this.total;
    }
}

function async countWithout(Counter counter, string name): Promise<Int> {
    print(name + " starts");
    await delay(20);
    counter.total = counter.total + 0;
    print(name + " once");
    await delay(90);
    counter.total = counter.total + 1;
    print(name + " done with " + counter.total);
    return counter.total;
}
