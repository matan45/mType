// The structural-equality conflict rule (MYT-274) in one file: its error used
// to be lost by the optimizer, which reported "Cannot compile null AST root".
class EqualsParent {
    public string label;

    public constructor(string label) {
        this.label = label;
    }

    public function hashCode(): int {
        return 1;
    }

    public function equals(EqualsParent other): bool {
        return this.label == other.label;
    }
}

class Child extends EqualsParent {
    public int extra;

    public constructor(string label, int extra) : super(label) {
        this.extra = extra;
    }
}

Child c = new Child("x", 1);
print(c.extra);

// Expected error: Class 'Child' inherits from 'EqualsParent' which declares its own hashCode/equals
