// MYT-728: accessors, toString and equality of a generic class.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
class Apple {
    public int grams = 4;
    public constructor() { }
}

@Data
class Slot<T> {
    private T? item;
    private int count;
}
class Mid<T> extends Slot<T> { }
class AppleSlot extends Mid<Apple> { }

class Holder<T> {
    @Getter @Setter private T value;
    private T hidden;
}

Slot<String> s = new Slot<String>();
s.setItem("abc");
s.setCount(2);
String? text = s.getItem();
if (text != null) { print(text.toString()); }
print(s.toString());
Slot<String> same = new Slot<String>();
same.setItem("abc");
same.setCount(2);
print(s.equals(same));
print(s.hashCode() == same.hashCode());
same.setCount(3);
print(s.equals(same));

AppleSlot a = new AppleSlot();
a.setItem(new Apple());
Apple? got = a.getItem();
if (got != null) { print(got.grams); }

Holder<Int> h = new Holder<Int>();
h.setValue(7);
print(h.getValue().getValue());
