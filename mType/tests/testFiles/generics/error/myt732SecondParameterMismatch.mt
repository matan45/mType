// MYT-732: the first parameter matches through T, the second does not match.
class Apple { }
class Pear { }
class Bag<T> { }

class Tray<T> { public function take(T x, int n): string { return "tray"; } }
class Sub extends Tray<Apple> { public function take(Apple x, string n): string { return "sub"; } }

print("unreachable");
