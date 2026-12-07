// MYT-632: a final field is assigned only by a constructor of its class,
// through `this`. An object-typed final field inside a
// function: the same compile error.
class Counter {
    public int n;
    constructor(int n) { this.n = n; }
}
class Holder {
    public final Counter fixed;
    constructor() { this.fixed = new Counter(1); }
}
function replace(): void {
    Holder h = new Holder();
    h.fixed = new Counter(5);
}
replace();
