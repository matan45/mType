// MYT-750: as in ambiguousWithNarrowerThird.mt, whatever the order.
class Apple { public constructor() { } }
class RedApple extends Apple { public constructor() : super() { } }

class Bag {
    public constructor() { }
    public function put(Object a, Apple b, Apple c): string { return "third"; }
    public function put(Object a, Apple b, Object c): string { return "first"; }
    public function put(Apple a, Object b, Object c): string { return "second"; }
}

print(new Bag().put(new RedApple(), new RedApple(), new RedApple()));
