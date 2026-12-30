// MYT-738: the bound of T is no supertype of Int, so `+` is a text.
interface Named { function name(): string; }
class Point implements Named {
    public constructor() {}
    public function name(): string { return "point"; }
}
function <T extends Named> broken(T item): int { return item + 1; }
print(broken<Point>(new Point()));
