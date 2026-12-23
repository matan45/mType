class ModelItem {
    public int id = 8;
    public function toString(): string { return "item"; }
}

@Builder @Getter @ToString
class ModelBox<T> { public T item; }
