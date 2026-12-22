// MYT-499: an override with a nullable parameter runs through a parent-typed
// receiver. The call name has no `?` and the lookup compared it with one, so
// the parent's method ran, for plain classes too.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
class Tray {
    public function wrap(Apple? x): string { return "tray"; }
    public function pick(Apple x): string { return "tray one"; }
    public function pick(Apple? x, int n): string { return "tray two"; }
}
class Mid extends Tray {
}
class Box extends Mid {
    public function wrap(Apple? x): string { return x == null ? "box null" : "box"; }
    public function pick(Apple? x, int n): string { return "box two"; }
}
function wrapIt(Tray tray, Apple? a): string { return tray.wrap(a); }

print(wrapIt(new Tray(), null));
print(wrapIt(new Mid(), null));
print(wrapIt(new Box(), null));
print(wrapIt(new Box(), new Apple(1)));
Tray tray = new Box();
print(tray.pick(new Apple(1)));
print(tray.pick(null, 2));
int hits = 0;
for (int i = 0; i < 20000; i = i + 1) {
    if (tray.wrap(null) == "box null") { hits = hits + 1; }
}
print(hits);

// Expected output:
// tray
// tray
// box null
// box
// tray one
// box two
// 20000
