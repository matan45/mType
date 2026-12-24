// MYT-744: A bare return gives null, which cannot be awaited.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Step { function run(int n): Promise<Int>; }
function async now(int n): Promise<Int> { return new Int(n); }
function async text(int n): Promise<String> { return new String("t" + n); }

Step step = n -> { return; };
