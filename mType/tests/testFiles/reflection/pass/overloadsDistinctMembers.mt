// MYT-542: same-arity overloads are distinct mirrors, and the lookup cache
// does not collapse them: getMethod(name, n) keeps answering the first
// declared overload (exact lookup by parameter types is MYT-550), before and
// after the overloads are listed.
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
int firstLookup = cls.getMethod("show", 1).getNativeHandle();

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
print("lookup answers the first overload: " + (firstLookup == oneArg[0]));
print("lookup is stable after listing: " + (cls.getMethod("show", 1).getNativeHandle() == firstLookup));
print("listing is stable: " + (cls.getDeclaredMethods()[1].getNativeHandle() == oneArg[1]));

// Expected output:
// one-parameter overloads listed: 2
// overloads are distinct: true
// lookup answers the first overload: true
// lookup is stable after listing: true
// listing is stable: true
