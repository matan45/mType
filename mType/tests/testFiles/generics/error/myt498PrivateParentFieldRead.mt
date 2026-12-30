// MYT-498: a private field of a generic parent stays private to the parent,
// read by its bare name as through a plain parent.
class Tag { }

class Base<T> {
    private int secret;
    public constructor() { this.secret = 1; }
}

class Kid extends Base<Tag> {
    public constructor(): super() {}
    public function peek(): int { return secret; }
}

print(new Kid().peek());
