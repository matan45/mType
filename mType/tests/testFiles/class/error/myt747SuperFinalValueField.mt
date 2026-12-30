// MYT-747: the parent's field is final: its value object cannot be replaced.
value class V {
    public int x;
    public constructor(int x) { this.x = x; }
}
class P { public final V v = new V(1); public constructor() { } }
class K extends P {
    public constructor() : super() { }
    public function go(): void { super.v.x = 3; }
}
new K().go();
