// MYT-732: the parent's T is Apple, so make() returns a Bag<Apple>.
class Apple { }
class Pear { }
class Bag<T> { }

class Tray<T> { public function make(): Bag<T> { return new Bag<T>(); } }
class Sub extends Tray<Apple> { public function make(): Bag<Pear> { return new Bag<Pear>(); } }

print("unreachable");
