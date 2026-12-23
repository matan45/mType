// MYT-734: a call through super.
class Animal { }
class Dog extends Animal {
    public function same(): bool { return super.equals(5); }
}
print(new Dog().same());
