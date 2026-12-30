// MYT-734: a bare call of the inherited equals.
class Dog {
    public function same(): bool { return equals(5); }
}
print(new Dog().same());
