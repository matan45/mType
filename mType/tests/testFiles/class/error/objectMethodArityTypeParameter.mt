class Holder<T> {
    private T value;

    constructor(T value) {
        this.value = value;
    }

    public function call(): bool {
        return this.value.equals();
    }
}
print("unreachable");
