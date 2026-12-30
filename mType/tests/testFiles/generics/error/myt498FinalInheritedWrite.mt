// MYT-498: a final field of a generic parent cannot be assigned by its bare
// name.
class Tag { }

class Base<T> {
    protected final int fixed = 1;
}

class Kid extends Base<Tag> {
    public constructor() { }
    public function change(): void { fixed = 2; }
}

new Kid().change();
