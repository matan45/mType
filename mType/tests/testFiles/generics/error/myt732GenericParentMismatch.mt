// MYT-732: the parent's T is Apple, so its parameter is a Bag<Apple>.
class Apple { }
class Pear { }
class Bag<T> { }

class Tray<T> { public function take(Bag<T> x): string { return "tray"; } }
class Sub extends Tray<Apple> { public function take(Bag<Pear> x): string { return "sub"; } }

print("unreachable");
