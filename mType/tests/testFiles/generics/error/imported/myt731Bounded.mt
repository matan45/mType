interface BoundedNamed { function name(): string; }
class BoundedFig implements BoundedNamed { public function name(): string { return "bounded fig"; } }
class BoundedBox<T extends BoundedNamed> {
    public T? item;
    public function label(): string {
        T? own = this.item;
        return own == null ? "empty" : own.name();
    }
}
