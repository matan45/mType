// MYT-719: an async body started by a reflective call resumes on the call stack
// of whoever settles its promise, not on that of its caller. Started two calls
// deep and resumed from the event loop, it read its locals from the wrong
// slots, or crashed.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/NullPointerException.mt";

class Worker {
    public constructor() { }
    public function async work(int a, int b): Promise<Int> {
        int x = a * 100;
        await delay(5);
        int y = b;
        await delay(5);
        print("work " + x + " " + y);
        return new Int(x + y);
    }
}

class Starter {
    public static function start(int a): Promise<Int> {
        int p1 = 1;
        int p2 = 2;
        int p3 = 3;
        Object[] args = new Object[2];
        args[0] = new Int(a);
        args[1] = new Int(7);
        Object? started = Class::forName("Worker").getMethod("work", 2).invoke(new Worker(), args);
        print("started " + (p1 + p2 + p3));
        if (started == null) { throw new NullPointerException("work gave no promise"); }
        return (Promise<Int>) started;
    }
    public static function deeper(int a): Promise<Int> {
        int q = 5;
        return Starter::start(a + q - 5);
    }
}

function async main(): Promise<void> {
    Promise<Int> first = Starter::deeper(3);
    Promise<Int> second = Starter::start(4);
    print("main waits");
    Int one = await first;
    Int two = await second;
    print("got " + one + " " + two);
}
await main();
