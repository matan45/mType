// MYT-565 probe 5c (WORKS WITH LIMITS): natural ordering inside a generic
// class. `compareTo` on a `T` element dispatches at run time by name, for both
// the primitive box `Int` and a value class implementing Comparable<Money>.
// Limits, one per line of output:
//   line 2: `Int` does not implement Comparable today (MYT-576 tripwire; it
//           flips to `true` once Int declares `implements Comparable<Int>`).
//   line 5: `isClassOf Comparable<T>` inside generic code is false even for a
//           Comparable<Money> element: the target `Comparable<T>` is not
//           substituted. A runtime guard in Stream.sorted() must test the raw
//           `Comparable`.
// Design element: natural ordering and Stream.sorted() (MYT-576).

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/interfaces/Comparable.mt";

value class Money implements Comparable<Money> {
    private int cents;
    public constructor(int cents) { this.cents = cents; }
    public function getCents(): int { return this.cents; }
    public function compareTo(Money other): int { return this.cents - other.getCents(); }
}

class Seq<T> {
    private T[] data;
    private int n;
    public constructor() {
        this.data = new T[4];
        this.n = 0;
    }
    public function push(T item): void {
        this.data[this.n] = item;
        this.n = this.n + 1;
    }
    public function maxNatural(): T {
        T best = this.data[0];
        for (int i = 1; i < this.n; i++) {
            if (this.data[i].compareTo(best) > 0) {
                best = this.data[i];
            }
        }
        return best;
    }
    public function headIsComparableRaw(): bool { return this.data[0] isClassOf Comparable; }
    public function headIsComparableOfT(): bool { return this.data[0] isClassOf Comparable<T>; }
}

Seq<Int> ints = new Seq<Int>();
ints.push(new Int(3));
ints.push(new Int(9));
ints.push(new Int(4));
Int top = ints.maxNatural();
print(top.getValue());
print(ints.headIsComparableRaw());
Seq<Money> wallet = new Seq<Money>();
wallet.push(new Money(150));
wallet.push(new Money(990));
Money most = wallet.maxNatural();
print(most.getCents());
print(wallet.headIsComparableRaw());
print(wallet.headIsComparableOfT());

// Expected output:
// 9
// false
// 990
// true
// false
