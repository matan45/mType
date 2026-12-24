// The type of a field is not checked, so a class may have an Int or a Bool
// field without the import. Such a field holds the plain value.
class Counter {
    public Int count = 4;
    public Bool active;
    public static Int made = 0;
    public constructor(bool on) { this.active = on; made++; }
    public function step(): string {
        if (!active) { return "off"; }
        count++;
        this.count++;
        return "count " + this.count;
    }
}

Counter on = new Counter(true);
print(on.step() + ", " + new Counter(false).step());
print("" + on.count);
print(on.active && !new Counter(false).active);
print("made " + Counter::made);

// Expected output:
// count 6, off
// 6
// true
// made 3

// Expected output:
// count 6, off
// 6
// true
// made 3
