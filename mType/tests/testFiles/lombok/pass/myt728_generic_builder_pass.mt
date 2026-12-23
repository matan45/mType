// MYT-728: the builder of a generic class takes its type arguments at
// `builder`. T1 is a class here: the generated factory needs another name.
import * from "../../lib/interfaces/Comparable.mt";
import * from "../../lib/primitives/Int.mt";
class Apple {
    public int grams = 4;
    public constructor() { }
}

class T1 { public int id = 1; }

@Builder @Getter
class Entry<K, V extends Comparable<V>> {
    private K key;
    private V value;
    private Apple? note;
}

@Builder @Getter
class Only<T extends T1> { private T item; }

Entry<Apple, Int> e = Entry::builder<Apple, Int>()
    .key(new Apple())
    .value(5)
    .note(null)
    .build();
print(e.getKey().grams);
print(e.getValue().getValue());
print(e.getNote() == null);

EntryBuilder<Apple, Int> half = Entry::builder<Apple, Int>().value(9);
print(half.key(new Apple()).build().getValue().getValue());
print(Only::builder<T1>().item(new T1()).build().getItem().id);
