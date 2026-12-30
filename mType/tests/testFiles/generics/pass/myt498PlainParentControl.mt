// MYT-498 control: the same bare read through a plain parent always worked.
class Engine {
    public function start(): string { return "vroom"; }
}

class Vehicle {
    protected Engine engine;
    constructor(Engine e) { engine = e; }
}

class Car extends Vehicle {
    constructor(Engine e): super(e) {}
    public function go(): string { return engine.start(); }
}

Car c = new Car(new Engine());
print(c.go());

// Expected output:
// vroom
