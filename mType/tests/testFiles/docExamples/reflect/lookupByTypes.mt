import * from "../../lib/reflect/Class.mt";

class Label { }

class Printer {
    public function show(int x): string {
        return "int";
    }

    public function show(Label l): string {
        return "label";
    }
}

Class c = Class::forName("Printer");
Class[] labelOnly = [Class::forName("Label")];
Method show = c.getMethod("show", labelOnly);
print(show.getParameterTypeNames()[0]);                                   // Label
print(c.getMethod(show.getName(), show.getParameterTypes()) == show);     // true
try {
    Method _either = c.getMethod("show", 1);
} catch (IllegalArgumentException e) {
    print(e.getMessage());   // Method show is ambiguous: show(int), show(Label). Use getMethod(name, Class[]) to pick one.
}
