// MYT-717: uncaught, it is reported as a NullPointerException of the script.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/NullPointerException.mt";

class Fruit { public constructor() { } }

Fruit[] fruits = new Fruit[1];
print(fruits[0].getClass().getName());
