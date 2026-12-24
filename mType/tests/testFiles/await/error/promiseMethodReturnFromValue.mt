// MYT-744: The same in a method.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Step { function run(int n): Promise<Int>; }
function async now(int n): Promise<Int> { return new Int(n); }
function async text(int n): Promise<String> { return new String("t" + n); }

class Tool {
    public constructor() { }
    public function f(int n): Promise<Int> { return new Int(n); }
}
