// MYT-744: Checked in an argument too.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Step { function run(int n): Promise<Int>; }
function async now(int n): Promise<Int> { return new Int(n); }
function async text(int n): Promise<String> { return new String("t" + n); }

function use(Step step): Promise<Int> { return step.run(1); }
use(n -> new Int(n));
