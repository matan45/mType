// MYT-738: no Int implements this interface, so `+` is a text.
interface Named { function name(): string; }
class Point implements Named {
    public constructor() {}
    public function name(): string { return "point"; }
}
Named n = new Point();
int x = n + 1;
print(x);
