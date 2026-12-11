// MYT-632: a final field is assigned only by a constructor of its class,
// through `this`. `c++` with the bare field name in a method is a store to
// the field like `this.c++`: a compile error (it compiled, and failed only
// when the method ran).
class Tally {
    public final int c;
    constructor() { this.c = 1; }
    public function bump(): void { c++; }
}
new Tally().bump();
