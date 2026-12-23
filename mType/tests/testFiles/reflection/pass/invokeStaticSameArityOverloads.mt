// MYT-550: static same-arity overloads, each looked up by its parameter
// types and invoked with a null receiver; a static method ignores a
// receiver that is passed anyway (Java).
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";

class Fmt {
    public static function show(int x): string {
        return "int " + x;
    }

    public static function show(string s): string {
        return "string " + s;
    }

    public static function show(float f): string {
        return "float " + f;
    }
}

Class cls = Class::forName("Fmt");
Class[] intType = [Class::forName("int")];
Class[] stringType = [Class::forName("string")];
Class[] floatType = [Class::forName("float")];
Object[] arg = new Object[1];

arg[0] = new Int(3);
print(cls.getMethod("show", intType).invoke(null, arg));
arg[0] = new String("x");
print(cls.getMethod("show", stringType).invoke(null, arg));
arg[0] = new Float(2.5);
print(cls.getMethod("show", floatType).invoke(null, arg));
arg[0] = new String("y");
print("receiver ignored: " + cls.getMethod("show", stringType).invoke(new Fmt(), arg));

// Expected output:
// int 3
// string x
// float 2.5
// receiver ignored: string y
