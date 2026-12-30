// ERROR: one interface with two different type arguments.
class A { public constructor() { } }
class P { public constructor() { } }
interface Mark<T> { }
class X implements Mark<A>, Mark<P> { public constructor() { } }
print(new X() != null);
