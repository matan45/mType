// The value of the store takes the object away: an exception, as for any store
// to a field of null.
value class V {
    public int x;
    public constructor(int x) { this.x = x; }
}
function f(): void {
    V? v = new V(1);
    if (v != null) { v.x = (v = null) == null ? 1 : 2; }
}
f();
