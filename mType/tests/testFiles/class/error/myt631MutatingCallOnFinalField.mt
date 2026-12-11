// MYT-631: the changed value object would have to be stored into a final
// field, which takes one store. The interpreter refused that store at run
// time and the inline-cache path let it through; now neither is reached.
value class Counter {
    public int n;
    public constructor(int n) { this.n = n; }
    public function bump(): void { this.n = this.n + 1; }
    public function get(): int { return this.n; }
}

class Keeper {
    public final Counter kept;
    public constructor() { this.kept = new Counter(1); }
    public function read(): int { return this.kept.get(); }
    public function poke(): void { this.kept.bump(); }
}

Keeper k = new Keeper();
k.poke();
print(k.read());
