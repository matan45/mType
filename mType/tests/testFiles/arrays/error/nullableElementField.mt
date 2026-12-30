// MYT-749 error: a field of an element that may be null.
class Point { public int x = 0; public constructor() { } }
Point?[] a = [new Point()];
print(a[0].x);
