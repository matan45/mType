// MYT-498: compound assignment and ++ / -- on a field inherited from a
// generic parent, by its bare name.
class Tag { }

class Base<T> {
    protected int count;
    public constructor() { this.count = 1; }
}

class Kid extends Base<Tag> {
    public constructor(): super() {}
    public function work(): string {
        count = count + 1;
        count += 2;
        count++;
        ++count;
        count--;
        return count + " " + this.count;
    }
}

print(new Kid().work());

// Expected output:
// 5 5
