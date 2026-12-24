// As genericFunctionResult.mt, in a return statement.
class Apple { public constructor() { } }
class Pear { public constructor() { } }
function <T> first(T[] values): T { return values[0]; }

function make(): Pear { return first<Apple>([new Apple()]); }
