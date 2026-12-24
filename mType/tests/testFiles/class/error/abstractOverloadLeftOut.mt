// MYT-742: the overload that was left out used to be callable: the call ran the
// program again from its start.
abstract class Shape {
    public abstract function scale(int by): int;
    public abstract function scale(int x, int y): int;
}
class Half extends Shape {
    @Override
    public function scale(int by): int { return by; }
}
Shape shape = new Half();
print(shape.scale(2, 3));
