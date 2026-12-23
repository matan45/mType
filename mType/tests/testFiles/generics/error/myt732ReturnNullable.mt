// MYT-732: a caller of Tray.make() uses the result without a null check.
class Apple { }
class Pear { }
class Bag<T> { }

class Tray { public function make(): Apple { return new Apple(); } }
class Sub extends Tray { public function make(): Apple? { return null; } }

print("unreachable");
