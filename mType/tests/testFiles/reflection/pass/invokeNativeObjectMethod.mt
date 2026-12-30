// MYT-549: Object's own toString / hashCode / equals have no compiled body;
// a reflective invoke of them on a class that does not declare them answers
// natively, as a direct call does. (The interop entry used to throw
// "Method 'Object::toString' has no bytecode".)
import * from "../../lib/reflect/Class.mt";

class Plain {
    public int x;

    public constructor(int x) {
        this.x = x;
    }
}

Plain p = new Plain(5);
Plain same = new Plain(5);
Object[] noArgs = new Object[0];
Class plain = Class::forName("Plain");

Method toStringMethod = plain.getMethod("toString", 0);
print("declared by: " + toStringMethod.getDeclaringClass().getName());
string viaInvoke = "" + toStringMethod.invoke(p, noArgs);
print("toString matches: " + (viaInvoke == p.toString()));

Method hashMethod = plain.getMethod("hashCode", 0);
string hash = "" + hashMethod.invoke(p, noArgs);
print("hashCode matches: " + (hash == "" + p.hashCode()));

Object[] sameArg = new Object[1];
sameArg[0] = same;
print("equals: " + plain.getMethod("equals", 1).invoke(p, sameArg));

// Expected output:
// declared by: Object
// toString matches: true
// hashCode matches: true
// equals: true
