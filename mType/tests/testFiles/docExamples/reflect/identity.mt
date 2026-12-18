import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Holder<T> {
    public T item;

    public constructor(T item) {
        this.item = item;
    }
}

Class closed = Class::forName("Holder<Int>");
print(closed == new Holder<Int>(new Int(7)).getClass());   // true
print(closed == Class::forName("Holder< Int >"));          // true: the same type
print(closed != Class::forName("Holder"));                 // true: open and closed differ
Field item = closed.getField("item");
print(item == closed.getField("item"));                    // true: one Field per field and type
print(item != Class::forName("Holder").getField("item"));  // true: the closed type's own (MYT-558)
