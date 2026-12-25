// MYT-748 error: Int and Bool are classes of the standard library, so a field
// of that type needs their import, as a parameter or a local always did.
class Counter {
    public Int count = 4;
    public Bool active;
    public constructor(bool on) { this.active = on; }
}

print(new Counter(true).count);
