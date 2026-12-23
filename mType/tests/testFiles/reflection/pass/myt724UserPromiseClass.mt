// MYT-724: a class the program names Promise takes the name; the promises of
// the async natives are not instances of it.
import * from "../../lib/reflect/Class.mt";

class Promise {
    public string label;
    public constructor(string label) { this.label = label; }
    public function toString(): string { return "mine " + this.label; }
}

Promise mine = new Promise("a");
Object o = mine;
print((o isClassOf Promise) + " " + mine.toString() + " " + (mine.getClass() == Class::forName("Promise")));

Object builtIn = delay(0);
print((builtIn isClassOf Object) + " " + (builtIn isClassOf Promise));
print(builtIn.getClass().getName() + " " + (builtIn.getClass() == mine.getClass()));
