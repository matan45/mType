// Bool - Object wrapper for boolean values
// Provides a pure OOP interface for boolean operations
//
// NAMES THE RUNTIME READS (MYT-569): pinned in mType/constants/StdlibContract.hpp
// (constants::stdlib::box). Rename here and there together, or the
// stdlibContractNames test in CollectionsTestSuite fails.
//   class: Bool   fields: value, which must stay field 0 (the VM unboxes by
//   name and by index 0)
import * from "../interfaces/Comparable.mt";

// Natural ordering (MYT-576): false before true.
public value class Bool implements Comparable<Bool> {
    private bool value;

    // Constructors
    public constructor(bool val) {
        this.value = val;
    }

    public constructor() {
        this.value = false;
    }

    // Accessors
    public function getValue(): bool {
        return this.value;
    }

    public function setValue(bool val): void {
        this.value = val;
    }

    // Logical operations - return new Bool objects
    public function and(Bool other): Bool {
        return new Bool(this.value && other.value);
    }

    public function or(Bool other): Bool {
        return new Bool(this.value || other.value);
    }

    public function xor(Bool other): Bool {
        bool result = (this.value || other.value) && !(this.value && other.value);
        return new Bool(result);
    }

    public function not(): Bool {
        return new Bool(!this.value);
    }

    // Comparison
    public function equals(Bool other): bool {
        return this.value == other.value;
    }

    public function compareTo(Bool other): int {
        if (this.value == other.value) return 0;
        if (this.value) return 1;
        return -1;
    }

    // Utility methods (Object interface)
    @Override
    public function toString(): string {
        return parsePrimitive(this.value);
    }

    @Override
    public function hashCode(): int {
        return hashCode(this.value);
    }

    // Static factory methods for common values
    // Static factory methods for common values
    public static function getTRUE(): Bool {
        return new Bool(true);
    }

    public static function getFALSE(): Bool {
        return new Bool(false);
    }
}
