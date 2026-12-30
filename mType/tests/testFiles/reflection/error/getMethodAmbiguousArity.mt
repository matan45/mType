// MYT-550 (D5): getMethod(name, paramCount) throws IllegalArgumentException
// when more than one method of the name has that many parameters; pick one
// by its parameter types with getMethod(name, Class[]).
import * from "../../lib/reflect/Class.mt";

class Label {
    public constructor() { }
}

class Printer {
    public constructor() { }

    public function show(int x): string {
        return "int";
    }

    public function show(Label l): string {
        return "Label";
    }
}

Method m = Class::forName("Printer").getMethod("show", 1);
print("FAIL: got " + m.getName());
