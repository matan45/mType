// MYT-717: getClass() on a null that slipped past the checker (a field nothing
// has set) throws the script's NullPointerException, as any other call does.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/NullPointerException.mt";

class Fruit { public constructor() { } }

function nameOf(Object o): string { return o.getClass().getName(); }

class Basket { public Fruit fruit; }
Basket empty = new Basket();
Basket full = new Basket();
full.fruit = new Fruit();

try {
    print(empty.fruit.getClass().getName());
} catch (NullPointerException e) {
    print("element: " + e.getMessage());
}
try {
    print(nameOf(empty.fruit));
} catch (NullPointerException e) {
    print("parameter: " + e.getMessage());
}
try {
    print(empty.fruit.getClass().getName());
} catch (Exception e) {
    print("as Exception: " + e.getMessage());
}
print("not null: " + nameOf(full.fruit));
Fruit? none = null;
Class? c = none?.getClass();
print("safe call: " + (c == null));
