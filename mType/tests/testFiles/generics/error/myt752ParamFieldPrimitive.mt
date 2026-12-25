// MYT-752 (1): the same for a field of a type parameter of the class.
class Cell<T> {
    public T value;

    public constructor(T value) { this.value = value; }

    public function reset(): void { this.value = 5; }
}

new Cell<Object>(new Object()).reset();
