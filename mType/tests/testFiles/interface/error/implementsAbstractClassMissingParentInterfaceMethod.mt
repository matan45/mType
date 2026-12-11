// MYT-595: abstract classes are checked against the whole interface closure
// too. Every method must be declared by the class or an ancestor (an abstract
// declaration counts). AbstractLst implements Lst<T>, which extends Coll<T>,
// but nothing in its chain declares Coll's size().

interface Coll<T> {
    function size(): int;
}

interface Lst<T> extends Coll<T> {
    function get(int index): T;
}

abstract class AbstractLst<T> implements Lst<T> {
    public constructor() {}
    public abstract function get(int index): T;
}

print("unreachable");

// Expected error: Class 'AbstractLst' must implement method 'size' from interface 'Coll<T>' (via 'Lst<T>')
