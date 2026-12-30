// MYT-744: another number of type parameters does not make an overload, as for methods.
function <A> show(A a): string { return "one"; }
function <A, B> show(A a): string { return "two"; }

print(show("a"));
