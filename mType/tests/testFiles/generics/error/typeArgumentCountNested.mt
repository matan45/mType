class Box<T> { public T? value; }
class Pair<K, V> { public K? key; public V? value; }
class Shelf { public Pair<Box<Object>, Box<Object, Object>>? pair; }
print("unreachable");
