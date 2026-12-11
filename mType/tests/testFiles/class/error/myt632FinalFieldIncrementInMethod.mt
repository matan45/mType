// MYT-632: a final field is assigned only by a constructor of its class,
// through `this`. `this.c++` in a method stores to the
// field: a compile error.
class Tally {
    public final int c;
    constructor() { this.c = 1; }
    public function bump(): void { this.c++; }
}
new Tally().bump();
