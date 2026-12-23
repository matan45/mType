// MYT-732: take(Apple) overrides the public take(T).
class Apple { }
class Pear { }
class Bag<T> { }

class Tray<T> { public function take(T x): string { return "tray"; } }
class Sub extends Tray<Apple> { private function take(Apple x): string { return "sub"; } }

print("unreachable");
