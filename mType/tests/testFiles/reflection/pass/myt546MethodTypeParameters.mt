// MYT-546: Method.getTypeParameters() lists the method's own type
// parameters as Class (U of one method and U of another are distinct
// mirrors); isGeneric() is true only when there are some; isSynthetic()
// marks the compiler's equals/hashCode.
import * from "../../lib/reflect/Class.mt";

class Num { }

class Shelf<T> {
    public function <U, R> convert(U source, R target): R { return target; }
    public function plain(Num n): Num { return n; }
}

class Crate {
    public function <U> keep(U item): U { return item; }
}

// All-int fields: the compiler synthesizes equals and hashCode.
class Size {
    public int width;
    public int depth;
    public constructor(int width, int depth) {
        this.width = width;
        this.depth = depth;
    }
}

Class shelf = Class::forName("Shelf");
Method convert = shelf.getDeclaredMethod("convert", 2);
Class[] methodParams = convert.getTypeParameters();
print("convert generic: " + convert.isGeneric() + ", params: " + convert.getTypeParameterNames().length);
print("method U: " + methodParams[0].getName() + " " + methodParams[0].isTypeParameter());
Class crateU = Class::forName("Crate").getDeclaredMethod("keep", 1).getTypeParameters()[0];
print("U of convert differs from U of keep: " + (methodParams[0] != crateU) + " (" + crateU.getName() + ")");
print("first parameter is method U: " + (convert.getParameterTypes()[0] == methodParams[0]));
print("same mirror again: " + (methodParams[1] == convert.getTypeParameters()[1]));
Class[] bounds = methodParams[1].getBounds();
print("R bound: " + bounds[0].getName());
Method plain = shelf.getDeclaredMethod("plain", 1);
print("plain generic: " + plain.isGeneric() + ", params: " + plain.getTypeParameters().length);
// Uses the synthesized equals so the optimizer keeps it.
print("structural: " + new Size(1, 2).equals(new Size(1, 2)));
print("equals synthetic: " + Class::forName("Size").getMethod("equals", 1).isSynthetic() +
      ", plain synthetic: " + plain.isSynthetic());

// Expected output:
// convert generic: true, params: 2
// method U: U true
// U of convert differs from U of keep: true (U)
// first parameter is method U: true
// same mirror again: true
// R bound: Object
// plain generic: false, params: 0
// structural: true
// equals synthetic: true, plain synthetic: false
