// MYT-744: Checked in a field too.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Step { function run(int n): Promise<Int>; }
function async now(int n): Promise<Int> { return new Int(n); }
function async text(int n): Promise<String> { return new String("t" + n); }

class Holder {
    public Step step = n -> now(n);
    public constructor() { this.step = n -> new Int(n); }
}
