// MYT-717: getClass() on a null that slipped past the checker (an unset array
// element) throws the script's NullPointerException, as any other call does.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/NullPointerException.mt";

class Fruit { public constructor() { } }

function nameOf(Object o): string { return o.getClass().getName(); }

Fruit[] fruits = new Fruit[2];
fruits[1] = new Fruit();
string[] words = new string[1];

try {
    print(fruits[0].getClass().getName());
} catch (NullPointerException e) {
    print("element: " + e.getMessage());
}
try {
    print(nameOf(fruits[0]));
} catch (NullPointerException e) {
    print("parameter: " + e.getMessage());
}
try {
    print(fruits[0].getClass().getName());
} catch (Exception e) {
    print("as Exception: " + e.getMessage());
}
print("not null: " + nameOf(fruits[1]));
Fruit? none = null;
Class? c = none?.getClass();
print("safe call: " + (c == null));
