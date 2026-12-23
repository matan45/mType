// The type arguments of a class with a one-letter name are checked as others are.
class Apple { public constructor() { } }
class Pear { public constructor() { } }
class H<T> { public T? item = null; public constructor() { } }

H h = new H<Apple>();
