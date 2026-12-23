// MYT-732: an abstract method is not implemented by a method with another type argument.
class Apple { }
class Pear { }
class Bag<T> { }

abstract class Tray { public abstract function take(Bag<Apple> x): string; }
class Sub extends Tray { public function take(Bag<Pear> x): string { return "sub"; } }

print("unreachable");
