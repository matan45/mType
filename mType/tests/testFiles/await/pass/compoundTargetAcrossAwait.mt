// The target of a compound assignment is evaluated once, before the await on
// the right side, and the old value is the one from before the await.

import { Int } from "../../lib/primitives/Int.mt";

string trace = "";

class Box {
    public int v = 1;
    public string s = "s";
}

int[] numbers = [10, 20, 30];
Box shared = new Box();

function at(int index): int { trace += "index "; return index; }
function box(): Box { trace += "box "; return shared; }

function async later(int value): Promise<Int> {
    trace += "later ";
    await delay(1);
    trace += "done ";
    return value;
}

function async run(): Promise<void> {
    int i = 0;
    numbers[i++] += await later(5);
    print(trace + numbers[0] + " i=" + i);
    trace = "";
    numbers[at(1)] *= await later(3);
    print(trace + numbers[1]);
    trace = "";
    box().v += await later(6);
    print(trace + shared.v);
    trace = "";
    box().s += await later(7);
    print(trace + shared.s);
    trace = "";
    int read = (numbers[at(2)] -= await later(1));
    print(trace + read + " " + numbers[2]);
    trace = "";
    i = 0;
    while (i < 3) {
        numbers[i++] += await later(1);
    }
    print(numbers[0] + " " + numbers[1] + " " + numbers[2] + " i=" + i);
}

await run();
