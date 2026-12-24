// MYT-744: Only an async function may leave the return of a Promise<void> out: this one ran on into the code behind it.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Step { function run(int n): Promise<Int>; }
function async now(int n): Promise<Int> { return new Int(n); }
function async text(int n): Promise<String> { return new String("t" + n); }

function f(): Promise<void> { print("f"); }
