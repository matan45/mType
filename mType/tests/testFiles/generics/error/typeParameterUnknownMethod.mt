// `Elem` can only be asked for what its bound or Object declares. This used to
// compile and to fail when the call ran.
class Animal { public function speak(): string { return "..."; } }

class Cage<Elem extends Animal> {
    private Elem inside;
    constructor(Elem inside) { this.inside = inside; }
    public function poke(): string { return this.inside.fly(); }
}
