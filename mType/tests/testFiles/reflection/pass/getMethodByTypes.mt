// MYT-550: Class.getMethod(name, Class[]) finds the method whose parameter
// types are exactly these (int and Int differ); the declared types round
// trip; a type parameter is also found by its erasure (Object); no match
// throws NoSuchMethodException.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Overloads {
    public constructor() { }

    public function take(int x): string {
        return "int";
    }

    public function take(Int x): string {
        return "Int";
    }

    public function take(string s, int n): string {
        return "string,int";
    }
}

class Store<T> {
    public constructor() { }

    public function put(T item): string {
        return "put";
    }
}

Class cls = Class::forName("Overloads");
Class[] intType = [Class::forName("int")];
Class[] boxType = [Class::forName("Int")];
Method takeInt = cls.getMethod("take", intType);
Method takeBox = cls.getMethod("take", boxType);
print("int and Int differ: " + (takeInt != takeBox));
print("int parameter: " + takeInt.getParameterTypeNames()[0]);
print("Int parameter: " + takeBox.getParameterTypeNames()[0]);

Class[] pairTypes = [Class::forName("string"), Class::forName("int")];
Method pair = cls.getDeclaredMethod("take", pairTypes);
print("round trip: " + (cls.getMethod(pair.getName(), pair.getParameterTypes()) == pair));

Class store = Class::forName("Store");
Class[] objectType = [Class::forName("Object")];
Method byParameter = store.getMethod("put", store.getTypeParameters());
Method byErasure = store.getMethod("put", objectType);
print("type parameter or erasure: " + (byParameter == byErasure));

Class[] floatType = [Class::forName("float")];
try {
    Method never = cls.getMethod("take", floatType);
    print("FAIL: found " + never.getName());
} catch (NoSuchMethodException e) {
    print(e.getMessage());
}

// Expected output:
// int and Int differ: true
// int parameter: int
// Int parameter: Int
// round trip: true
// type parameter or erasure: true
// Method not found: take(float)
