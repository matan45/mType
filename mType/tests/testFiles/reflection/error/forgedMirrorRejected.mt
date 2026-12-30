// MYT-543: a Field built some other way than by reflection is refused. Field's
// constructor is private, so script code cannot call it; making it accessible
// through reflection does build an object, even one that carries a real field
// id (read here from the real mirror's private _nativeHandle, through
// reflection), but the natives accept only the canonical Field of that id.
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";

class Target {
    public int x;

    public constructor() {
        this.x = 1;
    }
}

Constructor fieldCtor = Class::forName("Field").getDeclaredConstructor(3);
fieldCtor.setAccessible(true);

Object[] parts = new Object[3];
Field idField = Class::forName("Field").getDeclaredField("_nativeHandle");
idField.setAccessible(true);
parts[0] = idField.get(Class::forName("Target").getField("x"));
parts[1] = new Int(0);
parts[2] = new String("x");
Field forged = (Field) fieldCtor.newInstance(parts);

Object value = forged.get(new Target());
print("Should not reach here: " + value);
