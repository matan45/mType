// MYT-691: an exception thrown after a wait has the place and the trace of its
// function; the caller that went on long ago is no part of it.
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";

class Item {
    public function check(int n): void {
        if (n > 0) { throw new Exception("bad " + n); }
    }
    public function async load(int n): Promise<Int> {
        await delay(1);
        this.check(n);
        return n;
    }
}

function startThem(Item item): Promise<Int> { return item.load(1); }

function async show(string title, Promise<Int> call): Promise<void> {
    try { await call; } catch (Exception e) {
        string trace = e.getStackTrace();
        print(title + e.getMessage() + ", check " + (indexOf(trace, "check") >= 0) + ", load " + (indexOf(trace, "load") >= 0)
            + ", line 8 " + (indexOf(trace, "asyncPlaceAfterResume.mt:8") >= 0)
            + ", line 12 " + (indexOf(trace, "asyncPlaceAfterResume.mt:12") >= 0)
            + ", startThem " + (indexOf(trace, "startThem") >= 0));
    }
}

function async main(): Promise<void> {
    Item item = new Item();
    Promise<Int> one = startThem(item);
    Promise<Int> two = startThem(item);
    print("both wait");
    await show("one: ", one);
    await show("two: ", two);
}

main();
