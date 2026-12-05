// MYT-596: the sound directions of the implements-check's nullability rule
// stay legal. An implementation may return `T` where the interface returns
// `T?` (it promises more), and may take `T?` where the interface takes `T`
// (it accepts more). The methods may also be inherited from a base class.

import * from "../../lib/primitives/Int.mt";

interface Lookup<T> {
    function find(int key): T?;
    function store(T item): void;
}

// Returns the non-nullable T, takes the nullable T?.
class AlwaysThere<T> implements Lookup<T> {
    private T item;
    private int nulls;
    public constructor(T item) { this.item = item; this.nulls = 0; }
    public function find(int key): T { return this.item; }
    public function store(T? item): void {
        if (item == null) { this.nulls = this.nulls + 1; }
    }
    public function nullCount(): int { return this.nulls; }
}

// Same signatures as the interface.
class Sometimes<T> implements Lookup<T> {
    private T? item;
    public constructor() { this.item = null; }
    public function find(int key): T? { return this.item; }
    public function store(T item): void { this.item = item; }
}

// Inherits both methods.
class Inherited extends AlwaysThere<Int> implements Lookup<Int> {
    public constructor() : super(new Int(9)) { }
}

AlwaysThere<Int> always = new AlwaysThere<Int>(new Int(4));
// Through the class the result is not nullable.
print("class receiver: " + always.find(0).getValue());
always.store(null);
print("nullable parameter: " + always.nullCount());

// Through the interface it is, and needs the check.
Lookup<Int> lookup = always;
Int? hit = lookup.find(0);
if (hit != null) { print("interface receiver: " + hit.getValue()); }

Lookup<Int> sometimes = new Sometimes<Int>();
print("empty: " + (sometimes.find(0) == null));
sometimes.store(new Int(5));
Int? stored = sometimes.find(0);
if (stored != null) { print("stored: " + stored.getValue()); }

Lookup<Int> inherited = new Inherited();
Int? inheritedHit = inherited.find(0);
if (inheritedHit != null) { print("inherited: " + inheritedHit.getValue()); }

// Expected output:
// class receiver: 4
// nullable parameter: 1
// interface receiver: 4
// empty: true
// stored: 5
// inherited: 9
