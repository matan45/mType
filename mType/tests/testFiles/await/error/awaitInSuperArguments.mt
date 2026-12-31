// Error: the arguments of the parent's constructor belong to the constructor.

import { Int } from "../../lib/primitives/Int.mt";

function async five(): Promise<Int> {
    return new Int(5);
}

class Base {
    public Int value;

    public constructor(Int value) {
        this.value = value;
    }
}

class Child extends Base {
    public constructor() : super(await five()) { }
}

print(new Child().value);
