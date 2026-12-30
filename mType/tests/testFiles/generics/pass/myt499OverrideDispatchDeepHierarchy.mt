// MYT-499: an override of one(T) runs through the generic parent type also when
// the object's class is two or more levels below it. Only the direct parent's
// type arguments were applied to the call, so the generic parent's method ran.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
class Tray<T> {
    public function one(T x): string { return "tray"; }
}
class Mid extends Tray<Apple> {
    public function one(Apple x): string { return "mid"; }
}
class Low extends Mid {
}
class Lowest extends Low {
    public function one(Apple x): string { return "lowest"; }
}
class Shelf<E> extends Tray<E> {
}
class Leaf extends Shelf<Apple> {
    public function one(Apple x): string { return "leaf"; }
}
class Rows<T> extends Tray<T[]> {
}
class AppleRows extends Rows<Apple> {
    public function one(Apple[] x): string { return "rows " + x.length; }
}

Apple apple = new Apple(1);
Tray<Apple> tray = new Low();
print(tray.one(apple));
tray = new Lowest();
print(tray.one(apple));
tray = new Leaf();
print(tray.one(apple));
tray = new Shelf<Apple>();
print(tray.one(apple));
Tray<Apple[]> rows = new AppleRows();
print(rows.one(new Apple[3]));

// Expected output:
// mid
// lowest
// leaf
// tray
// rows 3
