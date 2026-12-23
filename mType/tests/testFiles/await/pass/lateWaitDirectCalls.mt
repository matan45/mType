import * from "../../lib/primitives/Int.mt";

// The first 300 calls find their promises settled, so work, work2 and outer
// are compiled. Then the function they call really waits: every result and
// every side effect must be as before, each effect once.
int effects = 0;

function mark(): void { effects = effects + 1; }

function async quick(int i): Promise<Int> { return new Int(i); }
function async slow(int i): Promise<Int> { await delay(1); return new Int(i); }

function pick(int i): Promise<Int> {
    if (i < 300) { return quick(i); }
    return slow(i);
}

function async work(int i): Promise<Int> {
    mark();
    Int v = await pick(i);
    return new Int(v.getValue() + 1);
}

function async work2(int i, int[] seen): Promise<Int> {
    seen[i] = seen[i] + 1;
    int k = i * 2;
    int v = 1000 + (await pick(i)).getValue();
    return new Int(v + k);
}

// No await here: the promise comes back settled, whether the callee waited.
function outer(int i): Promise<Int> {
    mark();
    Promise<Int> p = slowFrom(i);
    mark();
    return p;
}

function async slowFrom(int i): Promise<Int> {
    if (i >= 300) { await delay(1); }
    mark();
    return new Int(i * 3);
}

function async main(): Promise<Int> {
    int[] seen = new int[310];
    int sum = 0;
    int wrong = 0;
    for (int i = 0; i < 310; i++) {
        int a = (await work(i)).getValue();
        int b = (await work2(i, seen)).getValue();
        int c = (await outer(i)).getValue();
        if (a != i + 1 || b != 1000 + 3 * i || c != 3 * i) {
            wrong = wrong + 1;
            print("wrong at " + i + ": " + a + " " + b + " " + c);
        }
        sum = sum + a + b + c;
    }
    int twice = 0;
    for (int i = 0; i < 310; i++) { if (seen[i] != 1) { twice = twice + 1; } }
    print("wrong: " + wrong + ", sum: " + sum);
    print("effects: " + effects + ", repeated: " + twice);
    return new Int(0);
}
await main();
