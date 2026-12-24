// MYT-742: @Override on a method that an extended interface declares, however
// far up and whatever type arguments the clauses on the way pass on. Only the
// interfaces of the `implements` clause itself were asked.
interface Source<T> { function next(T last): T; function next(T last, int skip): T; }
interface Middle<K, V> extends Source<V> { function key(): K; }
interface Texts extends Middle<Int, String> { }
interface Loud extends Texts { @Override function next(String last): String; }

class Words implements Texts {
    @Override public function next(String last): String { return last + "+"; }
    @Override public function next(String last, int skip): String { return last + skip; }
    @Override public function key(): Int { return new Int(7); }
}
class Echo<T> implements Middle<T, T> {
    private T first;
    public constructor(T first) { this.first = first; }
    @Override public function next(T last): T { return last; }
    @Override public function next(T last, int skip): T { return this.first; }
    @Override public function key(): T { return this.first; }
}
abstract class Shouts implements Loud {
    @Override public function next(String last, int skip): String { return "skip"; }
    @Override public function key(): Int { return new Int(1); }
    @Override public abstract function next(String last): String;
}
class Shout extends Shouts {
    @Override public function next(String last): String { return last + "!"; }
}

import { Int } from "../../lib/primitives/Int.mt";
import { String } from "../../lib/primitives/String.mt";
Source<String> words = new Words();
print(words.next(new String("a")));
print(words.next(new String("a"), 2));
Middle<String, String> echo = new Echo<String>(new String("first"));
print(echo.next(new String("b")) + " " + echo.next(new String("b"), 1) + " " + echo.key());
Loud loud = new Shout();
print(loud.next(new String("c")) + " " + loud.next(new String("c"), 1) + " " + loud.key());
