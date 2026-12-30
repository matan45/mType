// MYT-748: also inside another type.
class Box<T> { public T v; public constructor(T v) { this.v = v; } }
Object o = new int[1];
print(o isClassOf Box<Missing>[]);
