// `!` of a promise used to be false whatever the promise gives.
import * from "../../lib/primitives/Bool.mt";

function async isReady(): Promise<Bool> { return false; }

print(!isReady());
