import * from "../../lib/reflect/Class.mt";

class Holder<T> {
    public T item;
    public Holder<T>? next;
    public int[] counts;

    public constructor(T item) {
        this.item = item;
        this.next = null;
        this.counts = new int[0];
    }
}

Class h = Class::forName("Holder");
print(h.getDeclaredField("item").getType().isTypeParameter());   // true: Holder's T
Field next = h.getDeclaredField("next");
print(next.getType().getName());                                  // Holder: erased
print(next.getTypeName());                                        // Holder<T>: as declared
print(next.isNullable());                                         // true
print(h.getDeclaredField("counts").getType().getName());          // int[]
