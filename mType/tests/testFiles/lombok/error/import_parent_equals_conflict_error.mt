// MYT-652: a class extending an imported parent that declares its own
// hashCode/equals must override both, as in one file (the parent was invisible
// to structural-equality synthesis). The error names the rule; it used to
// surface as "Cannot compile null AST root".
import * from "imported/ImpEqualsParent.mt";

class Child extends ImpEqualsParent {
    public int extra;

    public constructor(string label, int extra) : super(label) {
        this.extra = extra;
    }
}

Child c = new Child("x", 1);
print(c.extra);

// Expected error: Class 'Child' inherits from 'ImpEqualsParent' which declares its own hashCode/equals
