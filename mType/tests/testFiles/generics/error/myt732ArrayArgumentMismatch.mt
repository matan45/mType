// MYT-732: an array of another generic type.
class Apple { }
class Pear { }
class Bag<T> { }

class Tray { public function take(Bag<Apple>[] x): string { return "tray"; } }
class Sub extends Tray { public function take(Bag<Pear>[] x): string { return "sub"; } }

print("unreachable");
