// MYT-740: `<T extends Measured, T extends Named>` is one type parameter: the
// class has one mirror for it, and getBounds() lists both bounds in order.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";

interface Measured { function size(): int; }
interface Named { function name(): string; }

class Shelf<T extends Measured, T extends Named, U> {
    public function <V extends Named, V extends Measured> put(V one): void { }
}
interface Rack<T extends Measured, T extends Named> { function get(): T; }

function show(string label, Class[] parameters): void {
    print(label + ": " + parameters.length);
    for (Class parameter : parameters) {
        string line = "  " + parameter.getName() + ":";
        for (Class bound : parameter.getBounds()) { line = line + " " + bound.getName(); }
        print(line);
    }
}

show("Shelf", Class::forName("Shelf").getTypeParameters());
show("Rack", Class::forName("Rack").getTypeParameters());
show("put", Class::forName("Shelf").getMethod("put", 1).getTypeParameters());
Class t = Class::forName("Shelf").getTypeParameters()[0];
print(Class::forName("Named").isAssignableFrom(t));

// Expected output:
// Shelf: 2
//   T: Measured Named
//   U: Object
// Rack: 1
//   T: Measured Named
// put: 1
//   V: Named Measured
// true
