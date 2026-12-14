// MYT-546: Method.getReturnType() is the declared return type as a Class:
// `void` is a primitive mirror (as Java's void.class), a class type is its
// class (before MYT-546 every class type read "Object"), a method's own
// type parameter is that parameter's mirror.
import * from "../../lib/reflect/Class.mt";

class Num { }

class Factory {
    public function nothing(): void { }
    public function count(): int { return 1; }
    public function make(): Num { return new Num(); }
    public function maybe(): Num? { return null; }
    public function many(): Num[] { return new Num[1]; }
    public function <U> echo(U value): U { return value; }
}

Class factory = Class::forName("Factory");
string[] names = ["nothing", "count", "make", "maybe", "many"];
for (int i = 0; i < names.length; i = i + 1) {
    Method m = factory.getDeclaredMethod(names[i], 0);
    Class r = m.getReturnType();
    print(names[i] + ": " + m.getReturnTypeName() + " -> " + r.getName() + " primitive=" + r.isPrimitive() +
          " nullable=" + m.isReturnNullable());
}
Method echo = factory.getDeclaredMethod("echo", 1);
Class u = echo.getReturnType();
print("echo: " + u.getName() + " typeParameter=" + u.isTypeParameter() + " same as its U: " +
      (u == echo.getTypeParameters()[0]));
print("make is Num: " + (factory.getDeclaredMethod("make", 0).getReturnType() == Class::forName("Num")));
print("void is forName(void): " + (factory.getDeclaredMethod("nothing", 0).getReturnType() == Class::forName("void")));

// Expected output:
// nothing: void -> void primitive=true nullable=false
// count: int -> int primitive=true nullable=false
// make: Num -> Num primitive=false nullable=false
// maybe: Num -> Num primitive=false nullable=true
// many: Num[] -> Num[] primitive=false nullable=false
// echo: U typeParameter=true same as its U: true
// make is Num: true
// void is forName(void): true
