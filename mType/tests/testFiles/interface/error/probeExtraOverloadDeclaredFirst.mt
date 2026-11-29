// MYT-565 probe 4b (tripwire): the interface declares ONE `add`; the class
// declares an extra overload `add(int, T)` BEFORE the matching `add(T)`.
// Only the class's first-declared overload is compared against the interface
// signature, so a correct implementation is rejected purely because of
// declaration order.
// Design element: a future `ArrayList.add(int index, T item)` next to
// `add(T item)` (MYT-573) must be declared after `add(T)` until MYT-581.
// Tripwire: flips when the implements-check matches name plus arity (MYT-581).

interface Pile<T> {
    function add(T item): bool;
}

class ArrPile<T> implements Pile<T> {
    private int n;
    public constructor() { this.n = 0; }
    public function add(int index, T item): bool { this.n = this.n + 1; return true; }
    public function add(T item): bool { this.n = this.n + 1; return true; }
}

print("unreachable");

// Expected error: Method 'add' in class 'ArrPile' has 2 parameters but interface
