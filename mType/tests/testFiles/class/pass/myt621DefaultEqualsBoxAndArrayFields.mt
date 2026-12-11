// MYT-621 (item 1) / MYT-620 (item 7): the default equals() and hashCode() of
// a class with a box, a value-object or an array field.
// The default equals compared such fields unequal, even a field against
// itself, so `new BoxField(new Int(5))` was never equal to anything and never
// matched as a HashMap key (the lookup at the end failed with "Cannot unbox
// Int"). The default hashCode hashed a boxed field by its address.
// Now: a box compares and hashes as the primitive it holds, a value object by
// its fields (it has no identity), an array by identity, as `==` does.
// A value class is equal to another with an equal box field, by equals() and
// by `==`.

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/collections/HashMap.mt";

class BoxField {
    public Int n;
    public constructor(Int n) { this.n = n; }
}

class StringBoxField {
    public String s;
    public constructor(String s) { this.s = s; }
}

class ArrayField {
    public int[] xs;
    public constructor(int[] xs) { this.xs = xs; }
}

class Mixed {
    public Int n;
    public string label;
    public constructor(Int n, string label) { this.n = n; this.label = label; }
}

value class Money {
    public Int cents;
    public constructor(Int cents) { this.cents = cents; }
}

class Wallet {
    public Money money;
    public constructor(Money money) { this.money = money; }
}

BoxField a = new BoxField(new Int(5));
BoxField b = new BoxField(new Int(5));
BoxField c = new BoxField(new Int(6));
Int shared = new Int(7);
print("box field equals: " + a.equals(b) + " " + a.equals(c) + " " +
      new BoxField(shared).equals(new BoxField(shared)));
print("box field hashCode: " + (a.hashCode() == b.hashCode()) + " " + (a.hashCode() == c.hashCode()));

print("string box field: " + new StringBoxField(new String("ab")).equals(new StringBoxField(new String("ab"))) +
      " " + new StringBoxField(new String("ab")).equals(new StringBoxField(new String("ac"))));

int[] xs = [1, 2];
int[] ys = [1, 2];
print("array field: " + new ArrayField(xs).equals(new ArrayField(xs)) + " " +
      new ArrayField(xs).equals(new ArrayField(ys)));
print("array field hashCode: " + (new ArrayField(xs).hashCode() == new ArrayField(xs).hashCode()));

print("mixed fields: " + new Mixed(new Int(1), "x").equals(new Mixed(new Int(1), "x")) + " " +
      new Mixed(new Int(1), "x").equals(new Mixed(new Int(1), "y")));

Money m1 = new Money(new Int(250));
Money m2 = new Money(new Int(250));
Money m3 = new Money(new Int(251));
print("value class with a box field: " + m1.equals(m2) + " " + (m1 == m2) + " " + m1.equals(m3) + " " + (m1 == m3));
print("value-object field: " + new Wallet(m1).equals(new Wallet(m2)) + " " + new Wallet(m1).equals(new Wallet(m3)) +
      " " + (new Wallet(m1).hashCode() == new Wallet(m2).hashCode()));

HashMap<BoxField, Int> map = new HashMap<BoxField, Int>();
map.put(a, new Int(1));
map.put(b, new Int(2));
map.put(c, new Int(3));
print("as a map key: " + map.size() + " " + map.get(new BoxField(new Int(5))).getValue());

// Expected output:
// box field equals: true false true
// box field hashCode: true false
// string box field: true false
// array field: true false
// array field hashCode: true
// mixed fields: true false
// value class with a box field: true true false false
// value-object field: true false true
// as a map key: 2 2
