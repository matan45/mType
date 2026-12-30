// MYT-499: a generated constructor of a subclass of Base<Apple?> takes the
// parent's `T? part` as `Apple?` (not `Apple??`) and its `T[] rest` as Apple[].
class Apple {
    public int grams = 4;
}
class Base<T> {
    public T? part;
    public T[] rest;
    public constructor(T? part, T[] rest) {
        this.part = part;
        this.rest = rest;
    }
}
@AllArgsConstructor
class Sub extends Base<Apple?> {
    public int count;
}

Sub s = new Sub(new Apple(), new Apple[3], 2);
Apple? part = s.part;
if (part != null) { print(part.grams); }
print(s.rest.length);
print(s.count);

// Expected output:
// 4
// 3
// 2
