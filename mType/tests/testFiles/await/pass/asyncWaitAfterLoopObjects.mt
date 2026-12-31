// MYT-693: objects a loop made and dropped are gone when the function around
// it waits afterwards, at the top level, in a function and in a method.
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";

class Cell {
    public int x;
    public constructor(int x) { this.x = x; }

    public function async sum(int rounds): Promise<Int> {
        int sum = this.x;
        for (int i = 0; i < rounds; i++) {
            Cell inLoop = new Cell(i);
            sum = sum + inLoop.x;
        }
        await delay(1);
        return sum + this.x;
    }
}

function async inFunction(): Promise<Int> {
    int sum = 0;
    for (int i = 0; i < 4; i++) {
        Cell inLoop = new Cell(i);
        if (i == 3) { break; }
        sum = sum + inLoop.x;
    }
    try {
        await delayReject(1, new Exception("in a function"));
    } catch (Exception e) {
        Cell after = new Cell(100);
        await delay(1);
        print("caught " + e.getMessage() + " " + after.x);
    }
    return sum;
}

int total = 0;
for (int i = 0; i < 3; i++) {
    Cell inLoop = new Cell(i);
    total = total + inLoop.x;
}
await delay(1);
print("top level " + total);
print((await inFunction()).getValue());
Cell cell = new Cell(7);
print((await cell.sum(5)).getValue());
