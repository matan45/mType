class Apple { }
class Gala extends Apple { }
interface Source<T> {
    function get(): T;
    function put(T item): void;
    function find(T? item): int;
    function <A> map(A seed): A;
}
interface Middle<U> extends Source<U> { }
interface Bad extends Middle<Apple> { function put(Gala item): void; }
