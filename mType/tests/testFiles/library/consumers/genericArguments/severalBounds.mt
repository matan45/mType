// MYT-740: two bounds in the library are still one type parameter.
class Book implements LibNamed, LibSized {
    public constructor() { }
    public function name(): string { return "book"; }
    public function size(): int { return 3; }
}
class Shelf<T extends LibNamed, T extends LibSized> extends LibBoth<T> {
    public constructor(T item) : super(item) { }
}
LibBoth<Book> both = new LibBoth<Book>(new Book());
string joined = both.join<Book>(new Book()) + new Shelf<Book>(new Book()).join<Book>(new Book());
string described = libDescribe<Book>(new Book()) + libDescribe(new Book());
