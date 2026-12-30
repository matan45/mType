// Float - Object wrapper for floating-point values
// Provides a pure OOP interface for float operations
//
// NAMES THE RUNTIME READS (MYT-569): pinned in mType/constants/StdlibContract.hpp
// (constants::stdlib::box). Rename here and there together, or the
// stdlibContractNames test in CollectionsTestSuite fails.
//   class: Float   fields: value, which must stay field 0 (the VM unboxes by
//   name and by index 0)
import * from "Bool.mt";
import * from "Int.mt";
import * from "../interfaces/Comparable.mt";

// Natural ordering (MYT-576): numeric, -0.0 and 0.0 equal, NaN after every
// number and equal to NaN (a total order, so sorting a list with NaN is defined).
public value class Float implements Comparable<Float> {
    private float value;

    // Constructors
    public constructor(float val) {
        this.value = val;
    }

    public constructor() {
        this.value = 0.0;
    }

    // Accessors
    public function getValue(): float {
        return this.value;
    }

    public function setValue(float val): void {
        this.value = val;
    }

    // Arithmetic operations - return new Float objects
    public function add(Float other): Float {
        return new Float(this.value + other.value);
    }

    public function subtract(Float other): Float {
        return new Float(this.value - other.value);
    }

    public function multiply(Float other): Float {
        return new Float(this.value * other.value);
    }

    public function divide(Float other): Float {
        return new Float(this.value / other.value);
    }

    public function modulo(Float other): Float {
        return new Float(this.value % other.value);
    }

    public function negate(): Float {
        return new Float(-this.value);
    }

    public function abs(): Float {
        if (this.value < 0.0) {
            return new Float(-this.value);
        }
        return new Float(this.value);
    }

    // Comparison operations
    public function equals(Float other): bool {
        return this.value == other.value;
    }

    public function compareTo(Float other): int {
        bool thisNaN = this.value != this.value;
        bool otherNaN = other.value != other.value;
        if (thisNaN || otherNaN) {
            if (thisNaN && otherNaN) return 0;
            if (thisNaN) return 1;
            return -1;
        }
        if (this.value < other.value) return -1;
        if (this.value > other.value) return 1;
        return 0;
    }

    public function lessThan(Float other): Bool {
        return new Bool(this.value < other.value);
    }

    public function lessThanOrEqual(Float other): Bool {
        return new Bool(this.value <= other.value);
    }

    public function greaterThan(Float other): Bool {
        return new Bool(this.value > other.value);
    }

    public function greaterThanOrEqual(Float other): Bool {
        return new Bool(this.value >= other.value);
    }

    // Type conversion
    public function toInt(): Int {
        // Truncates toward zero. MYT-609: float -> int narrowing is explicit;
        // the implicit store this used kept the float in the int variable.
        return new Int((int) this.value);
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

    // Static utility methods
    public static function min(Float a, Float b): Float {
        if (a.value < b.value) {
            return a;
        }
        return b;
    }

    public static function max(Float a, Float b): Float {
        if (a.value > b.value) {
            return a;
        }
        return b;
    }
}
