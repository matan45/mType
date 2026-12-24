// MYT-738: what a finally block has to do at its end belongs to the call, not to
// the program: another task that runs while the block waits does not see it.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";

function async fail(int ms, string text): Promise<Int> {
    await delay(ms);
    throw new Exception(text);
}

// Started through reflection, a task goes on by itself while the script waits.
class Tasks {
    private static bool otherDone = false;
    public constructor() {}

    public function async waitsInFinally(): Promise<Int> {
        try {
            throw new Exception("waiting");
        } finally {
            while (!Tasks::otherDone) { await delay(1); }
            print("finally of the first task");
        }
    }

    public function async otherTask(): Promise<Int> {
        int n = 0;
        try {
            await delay(5);
            print("other task: try");
            n = 1;
        } finally {
            print("other task: finally");
        }
        try {
            await fail(1, "of its own");
        } catch (Exception e) {
            await delay(1);
            print("other task caught " + e.getMessage());
            n++;
        }
        Tasks::otherDone = true;
        return new Int(n);
    }
}

function start(string name): Object {
    Tasks tasks = new Tasks();
    return tasks.getClass().getMethod(name, 0).invoke(tasks, new Object[0]);
}

function async both(): Promise<Int> {
    Object first = start("waitsInFinally");
    Object second = start("otherTask");
    Object n = await second;
    try {
        await first;
        print("lost");
    } catch (Exception e) {
        print("then " + e.getMessage());
    }
    return (Int) n;
}

function async jumps(): Promise<Int> {
    int sum = 0;
    for (int i = 0; i < 4; i++) {
        try {
            try {
                await delay(1);
                if (i == 1) { continue; }
                if (i == 3) { return new Int(sum); }
                sum = sum + (await otherValue(i)).getValue();
            } finally {
                await delay(1);
                sum = sum + 100;
            }
        } finally {
            print("round " + i + " sum " + sum);
        }
    }
    return new Int(0 - 1);
}

function async otherValue(int i): Promise<Int> {
    await delay(1);
    return new Int(i + 1);
}

function async rejected(): Promise<Int> {
    try {
        return new Int(1 + (await fail(1, "rejected")).getValue());
    } finally {
        print("finally of rejected");
    }
}

function async main(): Promise<Int> {
    print((await both()).getValue());
    print((await jumps()).getValue());
    try {
        print(1000 + (await rejected()).getValue());
    } catch (Exception e) {
        print("caught " + e.getMessage());
    } finally {
        await delay(1);
        print("end");
    }
    return new Int(0);
}

await main();

// The script itself waits in a finally block while the task runs its own try
// statements.
try {
    Object other = start("otherTask");
    try {
        throw new Exception("of the script");
    } finally {
        await other;
        print("finally of the script");
    }
} catch (Exception e) {
    print("caught " + e.getMessage());
}
