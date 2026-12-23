// MYT-732: the override takes another type argument than the parent.
class Apple { }
class Pear { }
class Bag<T> { }

class Tray { public function take(Bag<Apple> x): string { return "tray"; } }
class Sub extends Tray { public function take(Bag<Pear> x): string { return "sub"; } }

print("unreachable");
