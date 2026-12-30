// MYT-752 (6): a Dog and a Pear have only Object in common. That is not
// chosen silently: `second<Object>(...)` says it.
class Dog { public constructor() { } }
class Pear { public constructor() { } }

function <T> second(T a, T b): T { return b; }

second(new Dog(), new Pear());
