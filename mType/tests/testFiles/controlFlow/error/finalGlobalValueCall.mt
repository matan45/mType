value class P {
    public int x = 0;
    public constructor() {}
    public function bump(): void { this.x = this.x + 1; }
}
final P p = new P();
function neverCalled(): void { p.bump(); }
print(p.x);
