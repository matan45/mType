// MYT-498: a method reads a field inherited from a generic parent by its
// bare name. The parent was looked up by the extends clause as written
// ("Holder<Engine>"), found nothing, and the read failed with MT-E1001
// "Variable 'engine' is not defined". The field's type is seen through the
// clause (T is Engine), so engine.start() resolves on Engine.
class Engine {
    public function start(): string { return "vroom"; }
}

class Holder<T> {
    protected T engine;
    constructor(T e) { engine = e; }
}

class Car extends Holder<Engine> {
    constructor(Engine e): super(e) {}
    public function go(): string { return engine.start(); }
}

function main(): void {
    Car c = new Car(new Engine());
    print(c.go());
}
main();

// Expected output:
// vroom
