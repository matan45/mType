// MYT-744: nothing would bind the type parameter.
import * from "../../lib/primitives/Int.mt";
interface Source<T> { function get(): T; }
class One implements Source {
    public constructor() { }
    public function get(): Int { return 1; }
}
