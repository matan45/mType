// MYT-538 canary for MYT-550: invoking a Method runs that exact overload.
// Today __reflect_invokeMethod re-resolves by name and argument count, so
// invoking show(Label) runs the first same-arity overload, show(int).
// The overload is picked as "the one whose parameter is not int" because
// getParameterTypes() reports a class-typed parameter as "Object" today.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";

class Label {
    public string text;

    public constructor(string text) {
        this.text = text;
    }
}

class Printer {
    public constructor() { }

    public function show(int x): string {
        return "int overload";
    }

    public function show(Label l): string {
        return "Label overload: " + l.text;
    }
}

Printer p = new Printer();
Method[] methods = Class::forName("Printer").getDeclaredMethods();
for (int i = 0; i < methods.length; i = i + 1) {
    Method m = methods[i];
    string t = m.getParameterTypes()[0];
    if (t != "int") {
        Object[] args = new Object[1];
        args[0] = new Label("hi");
        print("show(Label) -> " + m.invoke(p, args));
    }
}

// Expected output:
// show(Label) -> Label overload: hi
