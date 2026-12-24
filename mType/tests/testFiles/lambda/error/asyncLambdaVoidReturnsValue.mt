// MYT-744: A block for Promise<void> has nothing to return.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Step { function run(int n): Promise<Int>; }
function async now(int n): Promise<Int> { return new Int(n); }
function async text(int n): Promise<String> { return new String("t" + n); }

interface Job { function run(): Promise<void>; }
Job job = async () -> { return 5; };
