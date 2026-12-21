// MYT-498: the parent's type parameter has a multi-letter name. The bare
// read is typed through the extends clause (Elem is Engine), exactly as
// this.engine is, so the result is a string.
class Engine {
    public function start(): string { return "vroom"; }
}

class Holder<Elem> {
    protected Elem engine;
    public constructor(Elem e) { this.engine = e; }
}

class Car extends Holder<Engine> {
    public constructor(Engine e): super(e) {}
    public function viaThis(): string { string s = this.engine.start(); return s; }
    public function bare(): string { string s = engine.start(); return s; }
}

Car c = new Car(new Engine());
print(c.viaThis());
print(c.bare());

// Expected output:
// vroom
// vroom
