// MYT-752 (6): T is Dog, and a Dog is no Pear.
class Dog { public constructor() { } }
class Pear { public constructor() { } }

function <T> second(T a, T b): T { return b; }

Pear pear = second(new Dog(), new Dog());
