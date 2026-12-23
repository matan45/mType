// MYT-728: @Data asks for equality, on a generic class too, so the parent's
// own pair is a conflict.
class Base<T> {
    public T? item;
    public function equals(Object other): bool { return true; }
    public function hashCode(): int { return 1; }
}
@Data
class Child<T> extends Base<T> { private int n; }
print("unreachable");
