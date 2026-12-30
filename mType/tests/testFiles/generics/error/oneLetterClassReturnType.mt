// The type arguments of a class with a one-letter name are checked as others are.
class Apple { public constructor() { } }
class Pear { public constructor() { } }
class H<T> { public T? item = null; public constructor() { } }

class Tree { public constructor() { } public function pick(): H<Apple> { return new H<Apple>(); } }
H<Pear> h = new Tree().pick();
