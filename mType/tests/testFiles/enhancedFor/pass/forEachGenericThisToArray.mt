// MYT-619: toArray() calls whose type inference cannot name the result must
// stay array loops. Inside a generic class, this.toArray() and other.toArray()
// return an unbound `T[]`, which infers as unknown; the declared return type
// (`T[]`) still says array.
import * from "../../lib/primitives/Int.mt";

class Tray<T> {
    private T[] slots;
    private int used;

    public constructor() {
        this.slots = new T[8];
        this.used = 0;
    }

    public function put(T item): void {
        this.slots[this.used] = item;
        this.used = this.used + 1;
    }

    public function toArray(): T[] {
        T[] result = new T[this.used];
        for (int i = 0; i < this.used; i = i + 1) {
            result[i] = this.slots[i];
        }
        return result;
    }

    public function countOwn(): int {
        int n = 0;
        for (T item : this.toArray()) {
            n = n + 1;
        }
        return n;
    }

    public function countOf(Tray<T> other): int {
        int n = 0;
        for (T item : other.toArray()) {
            n = n + 1;
        }
        return n;
    }
}

function main(): void {
    Tray<Int> a = new Tray<Int>();
    a.put(new Int(1));
    a.put(new Int(2));
    Tray<Int> b = new Tray<Int>();
    b.put(new Int(3));
    print("this.toArray(): " + a.countOwn());
    print("other.toArray(): " + a.countOf(b));

    int sum = 0;
    for (Int v : a.toArray()) {
        sum = sum + v.getValue();
    }
    print("from outside: " + sum);
}
main();

// Expected output:
// this.toArray(): 2
// other.toArray(): 1
// from outside: 3
