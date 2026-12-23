class Apple { }
class Gala extends Apple { }
interface Source<T> {
    function get(): T;
    function put(T item): void;
    function find(T? item): int;
    function <A> map(A seed): A;
}
interface Bad extends Source<Apple> { function map(Apple seed): Apple; }
