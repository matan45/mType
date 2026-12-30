// MYT-538 canary for MYT-550: invoking a Method runs that exact overload,
// also when another overload has the same number of parameters. Before
// MYT-550 invoke re-resolved by name and argument count and ran show(int).
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";

class Label {
    public string text;

    public constructor(string text) {
        this.text = text;
    }
}

class Printer {
    public constructor() { }

    public function show(int x): string {
        return "int overload: " + x;
    }

    public function show(Label l): string {
        return "Label overload: " + l.text;
    }
}

Printer p = new Printer();
Class cls = Class::forName("Printer");
Class[] labelType = [Class::forName("Label")];
Class[] intType = [Class::forName("int")];

Object[] labelArgs = new Object[1];
labelArgs[0] = new Label("hi");
print("show(Label) -> " + cls.getMethod("show", labelType).invoke(p, labelArgs));

Object[] intArgs = new Object[1];
intArgs[0] = new Int(5);
print("show(int) -> " + cls.getMethod("show", intType).invoke(p, intArgs));

// Expected output:
// show(Label) -> Label overload: hi
// show(int) -> int overload: 5
