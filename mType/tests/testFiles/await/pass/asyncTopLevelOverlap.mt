// MYT-695: the top level waits like an async function: what it started goes on
// meanwhile, its variables and objects are there afterwards, and functions that
// ran meanwhile changed the globals.
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";

class Cell { public int x; public constructor(int x) { this.x = x; } }

int shared = 1;

function async change(int by): Promise<Int> {
    await delay(1);
    shared = shared + by;
    print("changed to " + shared);
    return shared;
}

Cell cell = new Cell(5);
Promise<Int> first = change(10);
Promise<Int> second = change(100);
print("top level: " + shared + " " + cell.x);
int before = shared;
int sum = before * 1000 + (await second).getValue();
Cell other = new Cell(6);
print("then: " + shared + " " + before + " " + sum + " " + cell.x + other.x);
for (int i = 0; i < 3; i++) {
    Cell inLoop = new Cell(i);
    Promise<Int> one = change(i);
    print("round " + inLoop.x + " got " + (await one).getValue());
}
try {
    await delayReject(1, new Exception("top"));
} catch (Exception e) {
    print("caught " + e.getMessage());
} finally {
    await delay(1);
    print("finally " + (await first).getValue());
}
