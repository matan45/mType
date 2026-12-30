// MYT-499: take(Apple[]) overrides take(T[]) of a Tray<Apple>. It was
// rejected as a failed override: only a bare `T` was seen through the clause.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
class Tray<T> {
    public function take(T[] xs): string { return "tray"; }
    public function wrap(T? x): string { return "tray"; }
    public function both(T x, T[][] ys): string { return "tray"; }
}
class AppleTray extends Tray<Apple> {
    public function take(Apple[] xs): string { return "apples " + xs.length; }
    public function wrap(Apple? x): string { return x == null ? "none" : "one"; }
    public function both(Apple x, Apple[][] ys): string { return "both " + x.grams; }
}

Tray<Apple> tray = new AppleTray();
print(tray.take(new Apple[3]));
print(tray.wrap(null));
print(tray.both(new Apple(7), new Apple[1][1]));

// Expected output:
// apples 3
// none
// both 7
