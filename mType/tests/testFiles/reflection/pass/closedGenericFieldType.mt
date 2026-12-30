// MYT-558: through a closed generic type, a field declared with the class's
// type parameter reports the type argument: T as Int, T? as Int (still
// nullable), T[] as Int[], Box<T> as the closed Box<Int>, List<T> as the
// closed List<Int>. Through the open Box it stays the type parameter T (a
// composite that mentions T is erased, D2). The name accessor keeps the
// declared spelling. getClass() of an instance gives the closed view.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/interfaces/List.mt";

class Box<T> {
    public T value;
    public T? spare;
    public T[]? items;
    public Box<T>? next;
    public List<T>? list;
    public int count;

    public constructor(T value) {
        this.value = value;
        this.spare = null;
        this.items = null;
        this.next = null;
        this.list = null;
        this.count = 0;
    }
}

Class closed = Class::forName("Box<Int>");
Class open = Class::forName("Box");

Field value = closed.getField("value");
print("value: " + value.getType().getName() + " same=" + (value.getType() == Class::forName("Int")) +
      " name=" + value.getTypeName());
Field spare = closed.getField("spare");
print("spare: " + spare.getType().getName() + " nullable=" + spare.isNullable());
Class items = closed.getField("items").getType();
print("items: " + items.getName() + " same=" + (items == Class::forName("Int[]")));
Class next = closed.getField("next").getType();
print("next: " + next.getName() + " same=" + (next == closed));
Class list = closed.getField("list").getType();
print("list: " + list.getName() + " same=" + (list == Class::forName("List<Int>")));
print("count: " + closed.getField("count").getType().getName());

Class openValue = open.getField("value").getType();
print("open value: " + openValue.getName() + " typeParameter=" + openValue.isTypeParameter());
print("open next: " + open.getField("next").getType().getName());

Box<Int> box = new Box<Int>(new Int(3));
print("instance view: " + box.getClass().getField("value").getType().getName());
print("other arguments: " + Class::forName("Box<String>").getField("value").getType().getName());

// Expected output:
// value: Int same=true name=T
// spare: Int nullable=true
// items: Int[] same=true
// next: Box<Int> same=true
// list: List<Int> same=true
// count: int
// open value: T typeParameter=true
// open next: Box
// instance view: Int
// other arguments: String
