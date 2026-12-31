// The await of a Promise<void>, and blockOn of one, wait and give no value: as
// a statement, and as the body of a lambda that gives none.

import * from "../../lib/primitives/Int.mt";

interface Act {
    function run(): void;
}

interface AsyncAct {
    function async run(): Promise<void>;
}

class Task {
    private Promise<void> work;

    public constructor(Promise<void> work) {
        this.work = work;
    }

    public function finish(): void {
        blockOn(this.work);
    }
}

function async say(string text): Promise<void> {
    await delay(0);
    print(text);
}

function async twice(): Promise<void> {
    await say("first");
    if (true) await say("second");
}

function async promised(): Promise<Promise<Int>> {
    return five();
}

function async five(): Promise<Int> {
    return new Int(5);
}

AsyncAct short = async () -> await say("async lambda");
AsyncAct long = async () -> { await say("async lambda with a block"); };
Act waiting = () -> blockOn(say("lambda"));
await short.run();
await long.run();
waiting.run();
await twice();
new Task(say("task")).finish();
for (int i = 0; i < 2; i++) await say("loop " + i);

// What an Object holds is known when it runs only.
Object work = say("object");
print(await work);

print(await await promised());
