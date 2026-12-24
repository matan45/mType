// MYT-741: a cast to A[] compares the element type A is bound to.
class Apple { public constructor() { } }
class Pear { public constructor() { } }

function <A> toRow(Object o): A[] { return (A[]) o; }
print(toRow<Apple>(new Apple[2]).length);
toRow<Pear>(new Apple[2]);
