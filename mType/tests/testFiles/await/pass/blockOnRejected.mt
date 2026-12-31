// A rejected promise makes blockOn throw what the promise was rejected with.

import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/RuntimeException.mt";
import * from "../../lib/primitives/Int.mt";

class NotReady extends RuntimeException {
    public int code;

    public constructor(int code) : super("not ready") {
        this.code = code;
    }
}

NotReady refused = new NotReady(42);

function async fail(int ms): Promise<Int> {
    if (ms > 0) {
        await delay(ms);
    }
    throw refused;
}

function read(int ms): int {
    try {
        return blockOn(fail(ms));
    } catch (NotReady e) {
        print("caught " + e.getMessage() + " " + e.code + " " + (e == refused));
        return -1;
    } finally {
        print("finally");
    }
}

print(read(0));
print(read(2));

try {
    blockOn(delayReject(1, new RuntimeException("timer")));
} catch (RuntimeException e) {
    print("caught " + e.getMessage());
}

// It leaves the function that waits, as any exception.
function pass(): int {
    return blockOn(fail(1)) + 1;
}
try {
    print(pass());
} catch (Exception e) {
    print("left " + e.getClass().getSimpleName());
}

// An async function that lets it out rejects its own promise.
function async outer(): Promise<Int> {
    return new Int(pass());
}
try {
    await outer();
} catch (NotReady e) {
    print("rejected " + e.code);
}
