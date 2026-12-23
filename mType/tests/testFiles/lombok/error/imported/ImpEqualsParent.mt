// MYT-652 helper (imported by import_parent_equals_conflict_error.mt, not a test
// itself): a parent that declares its own hashCode and equals.
class ImpEqualsParent {
    public string label;

    public constructor(string label) {
        this.label = label;
    }

    public function hashCode(): int {
        return 1;
    }

    public function equals(ImpEqualsParent other): bool {
        return this.label == other.label;
    }
}
