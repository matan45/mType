import * from "../../lib/reflect/Class.mt";

class Service { }

try {
    Method _m = Class::forName("Service").getMethod("absent", 0);
} catch (NoSuchMethodException e) {
    print(e.getMessage());   // Method not found: absent
}
try {
    Class _c = Class::forName("Nope");
} catch (ClassNotFoundException e) {
    print(e.getMessage());   // Class not found: Nope
}
try {
    Field _f = Class::forName("Service").getField("missing");
} catch (ReflectiveOperationException e) {
    print(e.getMessage());   // Field not found: missing
}
