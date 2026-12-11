// MYT-632: the run-time check is the backstop for a constructor that stores
// a final field twice. The store site gets hot first (its inline cache holds
// the field, the constructor is compiled), then one object takes a second
// store: both tiers refuse it. The inline-cache path used to store it.
class Twice {
    public final int c;
    constructor(int n) {
        for (int i = 0; i < n; i++) {
            this.c = i;
        }
    }
}
int total = 0;
for (int k = 0; k < 20000; k++) {
    Twice t = new Twice(1);
    total = total + t.c + 1;
}
print("warm " + total);
Twice bad = new Twice(2);
print("second store allowed: " + bad.c);
