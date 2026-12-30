// MYT-749 error: a store to a field of an element that may be null.
class Point { public int x = 0; public constructor() { } }
Point?[] a = [new Point()];
a[0].x = 3;
