// MYT-732: take(Bag<Apple>) overrides the final take(Bag<T>).
class Apple { }
class Pear { }
class Bag<T> { }

class Tray<T> { public final function take(Bag<T> x): string { return "tray"; } }
class Sub extends Tray<Apple> { public function take(Bag<Apple> x): string { return "sub"; } }

print("unreachable");
