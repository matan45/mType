// MYT-750: each of the first two takes one argument better than the other. The
// third is better than the first only, so the call stays ambiguous.
class Apple { public constructor() { } }
class RedApple extends Apple { public constructor() : super() { } }

function put(Object a, Apple b, Object c): string { return "first"; }
function put(Apple a, Object b, Object c): string { return "second"; }
function put(Object a, Apple b, Apple c): string { return "third"; }

print(put(new RedApple(), new RedApple(), new RedApple()));
