// MYT-542: same-arity overloads are distinct mirrors, and the lookup cache
// does not collapse them. MYT-550 (D5, a deliberate change): getMethod(name,
// n) is ambiguous for them (IllegalArgumentException, it used to answer the
// first declared overload); each is found by its parameter types, before
// and after the overloads are listed.
import * from "../../lib/reflect/Class.mt";

class Printer {
    public constructor() {
    }

    public function show(int x): string {
        return "int " + x;
    }

    public function show(string s): string {
        return "string " + s;
    }

    public function show(int x, int y): string {
        return "pair";
    }
}

Class cls = Class::forName("Printer");
Class[] intType = [Class::forName("int")];
Class[] stringType = [Class::forName("string")];
int byInt = cls.getMethod("show", intType).getNativeHandle();
int byString = cls.getMethod("show", stringType).getNativeHandle();

Method[] declared = cls.getDeclaredMethods();
int[] oneArg = new int[2];
int count = 0;
for (int i = 0; i < declared.length; i = i + 1) {
    if (declared[i].getName() == "show" && declared[i].getParameterCount() == 1) {
        oneArg[count] = declared[i].getNativeHandle();
        count = count + 1;
    }
}

print("one-parameter overloads listed: " + count);
print("overloads are distinct: " + (oneArg[0] != oneArg[1]));
print("lookups by types answer each overload: " + (byInt == oneArg[0] && byString == oneArg[1]));
try {
    Method never = cls.getMethod("show", 1);
    print("FAIL: answered " + never.getParameterTypeNames()[0]);
} catch (IllegalArgumentException e) {
    print("arity lookup: " + e.getMessage());
}
print("the only two-parameter overload: " + cls.getMethod("show", 2).getParameterCount());
print("lookup is stable after listing: " + (cls.getMethod("show", intType).getNativeHandle() == byInt));
print("listing is stable: " + (cls.getDeclaredMethods()[1].getNativeHandle() == oneArg[1]));

// Expected output:
// one-parameter overloads listed: 2
// overloads are distinct: true
// lookups by types answer each overload: true
// arity lookup: Method show is ambiguous: show(int), show(string). Use getMethod(name, Class[]) to pick one.
// the only two-parameter overload: 2
// lookup is stable after listing: true
// listing is stable: true
