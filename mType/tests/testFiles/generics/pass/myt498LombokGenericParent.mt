// MYT-498: @AllArgsConstructor on a subclass of a generic parent takes the
// parent's fields too, typed through the extends clause (Part is Engine, and
// at depth 2 through Middle<Elem>), and forwards them to super(...). The
// parent was not found, so the constructor had only the subclass's own
// fields.
import * from "../../lib/reflect/Class.mt";

class Engine {
    public function start(): string { return "vroom"; }
}

class Base<Part> {
    protected Part part;
    public constructor(Part p) { this.part = p; }
    public function getPart(): Part { return this.part; }
}

@AllArgsConstructor
@Getter
class Car extends Base<Engine> {
    private string label;
}

class Middle<Elem> extends Base<Elem> {
    protected int size;
    public constructor(Elem p, int size): super(p) { this.size = size; }
}

@AllArgsConstructor
@Getter
class Truck extends Middle<Engine> {
    private string label;
}

Car c = new Car(new Engine(), "red");
print(c.getLabel() + " " + c.getPart().start());
Truck t = new Truck(new Engine(), 4, "big");
print(t.getLabel() + " " + t.getPart().start());
string[] carTypes = Class::forName("Car").getDeclaredConstructor(2).getParameterTypeNames();
print("Car(" + carTypes[0] + ", " + carTypes[1] + ")");
string[] truckTypes = Class::forName("Truck").getDeclaredConstructor(3).getParameterTypeNames();
print("Truck(" + truckTypes[0] + ", " + truckTypes[1] + ", " + truckTypes[2] + ")");

// Expected output:
// red vroom
// big vroom
// Car(Engine, string)
// Truck(Engine, int, string)
