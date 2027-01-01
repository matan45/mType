import * from "../../lib/primitives/Int.mt";

function async load(int id): Promise<Int> {
    await delay(10);
    return new Int(id * 10);
}

class Cache {
    public int value;

    public constructor(int id) {
        this.value = blockOn(load(id));     // a constructor cannot be async
    }
}

function total(int a, int b): int {
    return blockOn(load(a)) + blockOn(load(b));
}

print(new Cache(4).value);
print(total(1, 2));
