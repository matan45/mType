import * from "../../lib/primitives/Int.mt";

import * from "../../lib/exceptions/Exception.mt";

// After the wait the promise is rejected, or the callee throws: the caller's
// catch gets it, code before the wait does not run again.
int entered = 0;
int cleaned = 0;

function async failing(int i): Promise<Int> {
    if (i >= 300) {
        await delay(1);
        if (i % 3 == 0) { throw new Exception("thrown " + i); }
        if (i % 3 == 1) { await delayReject(1, new Exception("rejected " + i)); }
    }
    return new Int(i);
}

function async middle(int i): Promise<Int> {
    entered = entered + 1;
    Int v = await failing(i);
    return new Int(v.getValue() + 1);
}

function enter(): void { entered = entered + 1; }

function async direct(int i): Promise<Int> {
    enter();
    if (i < 300) { return new Int(i); }
    await delayReject(1, new Exception("direct " + i));
    return new Int(-1);
}

function async guarded(int i): Promise<Int> {
    int result = 0;
    try {
        result = (await middle(i)).getValue();
    } catch (Exception e) {
        print("caught " + e.getMessage());
        result = -i;
    } finally {
        cleaned = cleaned + 1;
    }
    return new Int(result);
}

function async main(): Promise<Int> {
    int sum = 0;
    for (int i = 0; i < 306; i++) {
        sum = sum + (await guarded(i)).getValue();
        try {
            sum = sum + (await direct(i)).getValue();
        } catch (Exception e) {
            print("main caught " + e.getMessage());
        }
    }
    print("sum: " + sum + ", entered: " + entered + ", cleaned: " + cleaned);
    return new Int(0);
}
await main();
