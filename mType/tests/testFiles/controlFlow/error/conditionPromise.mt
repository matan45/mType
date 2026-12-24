// A forgotten await: the promise itself used to count as true.
import * from "../../lib/primitives/Bool.mt";

function async isReady(): Promise<Bool> { return false; }

if (isReady()) {
    print("ready");
}
