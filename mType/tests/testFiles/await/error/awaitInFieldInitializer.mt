// Error: the initializer of a field runs when the object is created, which
// nothing can suspend.

import { Int } from "../../lib/primitives/Int.mt";

function async five(): Promise<Int> {
    return new Int(5);
}

class Reader {
    public Int value = await five();

    public constructor() { }
}

print(new Reader().value);
