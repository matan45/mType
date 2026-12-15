// MYT-547: getClass() returns a Class, which lives in lib/reflect/Class.mt;
// without that import the call does not compile, and the error names it.
class Point {
    public constructor() {
    }
}

Point p = new Point();
print(p.getClass());
