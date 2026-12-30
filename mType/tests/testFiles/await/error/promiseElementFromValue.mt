// MYT-744: The same for an array element.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Step { function run(int n): Promise<Int>; }
function async now(int n): Promise<Int> { return new Int(n); }
function async text(int n): Promise<String> { return new String("t" + n); }

Promise<Int>[] promises = new Promise<Int>[2];
promises[0] = new Int(5);
