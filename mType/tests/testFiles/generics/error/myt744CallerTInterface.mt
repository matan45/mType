// MYT-744: the T of the caller is not the T of the receiver's class: a generic method of an interface.
import * from "../../lib/primitives/Int.mt";

interface Source<T> {
    function <W> conv(W w): W;
}
class Use<T> {
    public function f(Source<Int> source, T t): Int {
        Int wrong = source.conv<T>(t);
        return wrong;
    }
}

print("unreachable");
