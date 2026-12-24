class Part { }
class Tool { }
class Crate<T> {
    protected T item;
    public constructor(T item) { this.item = item; }
}
class PartCrate extends Crate<Part> {
    public constructor() : super(new Part()) { }
    public function f(): Tool { Tool wrong = super.item; return wrong; }
}
new PartCrate().f();
