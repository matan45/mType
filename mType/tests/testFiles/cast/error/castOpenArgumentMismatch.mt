// MYT-741: the argument the cast writes out is compared too.
class Apple { public constructor() { } }
class Pear { public constructor() { } }
class Pair<K, V> { public constructor() { } }

function <A> toPair(Object o): Pair<Pear, A> { return (Pair<Pear, A>) o; }
toPair<Apple>(new Pair<Apple, Apple>());
