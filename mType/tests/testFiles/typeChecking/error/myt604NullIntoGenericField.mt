// MYT-604 (1): a field whose type mentions a type parameter (`Chain<T>`) was
// never checked (MYT-600 skips type-parameter types). A literal null is now
// checked before that skip, so it needs `Chain<T>?`.

class Chain<T> {
    public T value;
    public Chain<T> next;
    public constructor(T value) {
        this.value = value;
        this.next = null;
    }
}

Chain<Object> c = new Chain<Object>(new Object());
