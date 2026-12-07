// MYT-632: a final field is assigned only by a constructor of its class,
// through `this`. A constructor of the class may not
// assign the final field of another object of it.
class Pair {
    public final int c;
    constructor(int c) { this.c = c; }
    constructor(Pair other, int c) {
        this.c = c;
        other.c = c;
    }
}
Pair first = new Pair(1);
Pair second = new Pair(first, 2);
