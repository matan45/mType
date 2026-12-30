// MYT-499: a Class carries no nullability: the interface and the parent of
// `extends Holder<Apple?> implements Sink<Apple?>` are Holder<Apple> and Sink<Apple>,
// the same objects as anywhere else. A nested `[]` is kept.
import * from "../../lib/reflect/Class.mt";

class Apple {
}
interface Sink<T> {
    function take(T x): void;
}
class Holder<T> {
    public T? value;
}
class AppleSink extends Holder<Apple?> implements Sink<Apple?> {
    public function take(Apple? x): void {
    }
}
class PlainSink extends Holder<Apple> implements Sink<Apple> {
    public function take(Apple x): void {
    }
}
class RowSink implements Sink<Holder<Apple[]>> {
    public function take(Holder<Apple[]> x): void {
    }
}

Class marked = new AppleSink().getClass();
Class plain = new PlainSink().getClass();
print(marked.getGenericInterfaces()[0].getName());
print(marked.getGenericInterfaces()[0] == plain.getGenericInterfaces()[0]);
print(marked.getGenericSuperclass() == plain.getGenericSuperclass());
print(marked.getField("value").getDeclaringClass() == plain.getField("value").getDeclaringClass());
print(new RowSink().getClass().getGenericInterfaces()[0].getName());

// Expected output:
// Sink<Apple>
// true
// true
// true
// Sink<Holder<Apple[]>>
