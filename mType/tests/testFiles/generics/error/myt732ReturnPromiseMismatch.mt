// MYT-732: the promised types are compared too.
class Apple { }
class Pear { }
class Bag<T> { }

class Tray { public function async make(): Promise<Apple> { return new Apple(); } }
class Sub extends Tray { public function async make(): Promise<Pear> { return new Pear(); } }

print("unreachable");
