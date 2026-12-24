// MYT-744: A block for a void method has nothing to return.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Step { function run(int n): Promise<Int>; }
function async now(int n): Promise<Int> { return new Int(n); }
function async text(int n): Promise<String> { return new String("t" + n); }

interface Act { function run(int n): void; }
Act act = n -> { return n; };
