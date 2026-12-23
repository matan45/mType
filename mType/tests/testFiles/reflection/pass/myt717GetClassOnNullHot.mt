// MYT-717: the same exception from compiled code.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/NullPointerException.mt";

class Fruit { public constructor() { } }

function isMissing(Fruit[] fruits, int i): int {
    try {
        fruits[i].getClass();
        return 0;
    } catch (NullPointerException e) {
        return 1;
    }
}

Fruit[] fruits = new Fruit[2];
fruits[1] = new Fruit();
int missing = 0;
for (int i = 0; i < 5000; i++) {
    missing = missing + isMissing(fruits, i % 2);
}
print(missing);
