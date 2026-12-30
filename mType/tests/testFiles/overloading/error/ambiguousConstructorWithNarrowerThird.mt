// MYT-750: constructors are chosen as functions are.
class Apple { public constructor() { } }
class RedApple extends Apple { public constructor() : super() { } }

class Bag {
    public constructor(Object a, Apple b, Object c) { }
    public constructor(Apple a, Object b, Object c) { }
    public constructor(Object a, Apple b, Apple c) { }
}

new Bag(new RedApple(), new RedApple(), new RedApple());
