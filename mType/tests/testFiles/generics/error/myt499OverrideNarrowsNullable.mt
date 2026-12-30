// MYT-499: a caller may pass null to `T?`, so an override takes null too.
class Apple {
    public int grams;
}
class Tray<T> {
    public function wrap(T? x): string { return "tray"; }
}
class PickyTray extends Tray<Apple> {
    public function wrap(Apple x): string { return "grams " + x.grams; }
}
print("unreachable");
