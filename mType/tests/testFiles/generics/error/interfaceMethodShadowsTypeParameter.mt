// MYT-740: as in a class, a method's own type parameter may not take the name
// of one of the interface.
interface Shape<T> {
    function get(): T;
    function <T> map(T other): T;
}
print("unreachable");
