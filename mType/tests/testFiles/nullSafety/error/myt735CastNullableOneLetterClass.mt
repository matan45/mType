// MYT-735: a class with a one-letter name is not a type parameter, for the
// null check of a function's arguments either.
class A { public constructor() {} }
function weigh(A a): int { return 1; }
A? maybe = null;
print(weigh((A) maybe));
