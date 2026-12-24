// The T a function returns is the call's type argument. The result had no type:
// this compiled, and the Pear was an Apple.
class Apple { public constructor() { } }
class Pear { public constructor() { } }
function <T> same(T value): T { return value; }

Pear pear = same<Apple>(new Apple());
