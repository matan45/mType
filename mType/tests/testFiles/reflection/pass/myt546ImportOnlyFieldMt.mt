// MYT-546: Field.mt now only imports Class.mt (which holds Field, Method,
// Constructor and Parameter), so a script that imports just Field.mt still
// sees Field and the Class its getType() returns.
import * from "../../lib/reflect/Field.mt";

class Num { }
class Holder {
    public Num value;
}

Class holder = Class::forName("Holder");
Field f = holder.getDeclaredField("value");
Class t = f.getType();
print(f.getName() + ": " + t.getName() + " declared by " + f.getDeclaringClass().getName());

// Expected output:
// value: Num declared by Holder
