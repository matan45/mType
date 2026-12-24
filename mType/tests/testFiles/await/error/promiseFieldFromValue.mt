// MYT-744: The same for a field.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Step { function run(int n): Promise<Int>; }
function async now(int n): Promise<Int> { return new Int(n); }
function async text(int n): Promise<String> { return new String("t" + n); }

class Holder {
    public Promise<Int> promise = now(1);
    public constructor() { this.promise = new Int(2); }
}
