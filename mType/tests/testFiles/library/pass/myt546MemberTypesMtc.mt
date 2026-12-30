// MYT-546 / MYT-545: member types as Class, the same from source and from a
// .mtc (format v19 records a method's own type parameters, so `U` reads as
// the method's type parameter, not a class).
import * from "../../lib/reflect/Class.mt";

interface Holder<T> { }
class Num { }

class Box<T> implements Holder<T> {
    public T? item;
    public Num? label;
    public constructor(Num? label) {
        this.label = label;
    }
    public function <U> convert(U input, T? fallback): U { return input; }
    public function count(): int { return 1; }
}

Class box = Class::forName("Box");
Field item = box.getDeclaredField("item");
print("item: " + item.getType() + " typeParameter=" + item.getType().isTypeParameter());
print("label: " + box.getDeclaredField("label").getType() + " nullable=" + box.getDeclaredField("label").isNullable());
Method convert = box.getDeclaredMethod("convert", 2);
Class[] params = convert.getParameterTypes();
print("convert: " + params[0] + ", " + params[1] + " -> " + convert.getReturnType());
print("convert generic: " + convert.isGeneric() + ", U is its own: " + (params[0] == convert.getTypeParameters()[0]));
print("fallback is Box's T: " + (params[1] == box.getTypeParameters()[0]));
print("count: " + box.getDeclaredMethod("count", 0).getReturnType() + " generic=" +
      box.getDeclaredMethod("count", 0).isGeneric());
print("ctor: " + box.getDeclaredConstructor(1).getParameterTypes()[0]);
print("interface: " + box.getInterfaces()[0] + " (" + box.getInterfaceNames()[0] + ")");

// Expected output:
// item: T typeParameter=true
// label: Num nullable=true
// convert: U, T -> U
// convert generic: true, U is its own: true
// fallback is Box's T: true
// count: int generic=false
// ctor: Num
// interface: Holder (Holder<T>)
