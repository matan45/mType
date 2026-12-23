// MYT-732: the method is declared two levels up.
class Apple { }
class Pear { }
class Bag<T> { }

class Tray<T> { public function take(Bag<T> x): string { return "tray"; } }
class Mid extends Tray<Apple> { }
class Sub extends Mid { public function take(Bag<Pear> x): string { return "sub"; } }

print("unreachable");
