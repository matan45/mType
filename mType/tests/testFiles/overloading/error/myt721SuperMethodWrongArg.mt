class Base {
    public function twice(int n): int { return n * 2; }
}
class Sub extends Base {
    public function twice(int n): int { return super.twice("x"); }
}
print(new Sub().twice(1));
