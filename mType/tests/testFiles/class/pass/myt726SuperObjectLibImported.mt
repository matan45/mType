// MYT-726: with lib/Object.mt imported its bodies run, for super.m() as for a
// call on the object (myt650ObjectLibImported).
import * from "../../lib/Object.mt";

class Base {
    public string label;
    public constructor(string label) { this.label = label; }
}
class Child extends Base {
    public constructor(string label): super(label) { }
    public function text(): string { return super.toString() + " " + super.hashCode(); }
    public function same(Object other): bool { return super.equals(other); }
}

Base base = new Base("a");
Child child = new Child("a");
print(base.toString() + " " + base.hashCode());
print(child.text());
print(child.same(child) + " " + child.same(new Child("a")));
