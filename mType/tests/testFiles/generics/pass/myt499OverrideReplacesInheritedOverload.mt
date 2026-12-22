// MYT-499: an override of take(T[]) replaces it for calls on the subclass, at
// any depth. Both used to be candidates, so the call was ambiguous.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
class Tray<T> {
    public function take(T[] xs): string { return "tray"; }
    public function wrap(T? x): string { return "tray"; }
    public function other(T[] xs): string { return "inherited " + xs.length; }
}
class Shelf<E> extends Tray<E> {
}
class AppleTray extends Shelf<Apple> {
    public function take(Apple[] xs): string { return "apples " + xs.length; }
    public function wrap(Apple? x): string { return x == null ? "none" : "one"; }
}
class BigTray extends AppleTray {
    public function take(Apple[] xs): string { return "big " + xs.length; }
}

AppleTray tray = new AppleTray();
print(tray.take(new Apple[2]));
print(tray.wrap(null));
print(tray.wrap(new Apple(1)));
print(tray.other(new Apple[4]));
AppleTray big = new BigTray();
print(big.take(new Apple[3]));
Tray<Apple> seen = big;
print(seen.take(new Apple[5]));
print(seen.wrap(null));

// Expected output:
// apples 2
// none
// one
// inherited 4
// big 3
// big 5
// none
