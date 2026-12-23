// MYT-732: a caller of Tray.make() expects an Apple.
class Apple { }
class Pear { }
class Bag<T> { }

class Tray { public function make(): Apple { return new Apple(); } }
class Sub extends Tray { public function make(): Pear { return new Pear(); } }

print("unreachable");
