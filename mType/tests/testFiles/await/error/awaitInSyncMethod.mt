// Error: a method that is not async cannot await.

import { Int } from "../../lib/primitives/Int.mt";

function async five(): Promise<Int> {
    return new Int(5);
}

class Reader {
    public constructor() { }

    public function read(): Int {
        return await five();
    }
}

print(new Reader().read());
