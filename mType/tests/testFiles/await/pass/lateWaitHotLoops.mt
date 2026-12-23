import * from "../../lib/primitives/Int.mt";

// The loops are compiled while everything is settled; at 900 the calls in
// them begin to wait, and at 905 they stop waiting again.
function async step(int i): Promise<Int> {
    if (i >= 900 && i < 905) { await delay(1); }
    return new Int(i);
}

class Counter {
    public int total = 0;
    public function async add(int i): Promise<Int> {
        this.total = this.total + (await step(i)).getValue();
        return new Int(this.total);
    }
}

function start(int i): Promise<Int> { return step(i); }

function async awaiting(): Promise<Int> {
    int sum = 0;
    for (int i = 0; i < 1500; i++) {
        sum = sum + (await step(i)).getValue();
    }
    return new Int(sum);
}

function async starting(): Promise<Int> {
    int sum = 0;
    Promise<Int> last = step(0);
    for (int i = 0; i < 1500; i++) {
        last = start(i);
        sum = sum + i;
    }
    return new Int(sum + (await last).getValue());
}

function async counting(): Promise<Int> {
    Counter c = new Counter();
    int last = 0;
    for (int i = 0; i < 1500; i++) {
        last = (await c.add(i)).getValue();
    }
    if (last != c.total) { print("last " + last + " total " + c.total); }
    return new Int(c.total);
}

print((await awaiting()).getValue());
print((await starting()).getValue());
print((await counting()).getValue());
int top = 0;
for (int i = 0; i < 1500; i++) {
    top = top + (await step(i)).getValue();
}
print(top);
