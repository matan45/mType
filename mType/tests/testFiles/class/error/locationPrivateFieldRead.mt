class Box { private int p; public constructor() { this.p = 1; } }
function <T> same(T x): T { return x; }
Box b = new Box();
print("before");
print(b.p); // here
