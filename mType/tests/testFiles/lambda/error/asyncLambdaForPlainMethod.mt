// MYT-744: The caller of run would get a Promise instead of an Int.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Step { function run(int n): Promise<Int>; }
function async now(int n): Promise<Int> { return new Int(n); }
function async text(int n): Promise<String> { return new String("t" + n); }

interface Num { function run(int n): Int; }
Num num = async n -> new Int(n);
