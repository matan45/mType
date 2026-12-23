// MYT-547, MYT-718: getClass() returns a Class, which lives in
// lib/reflect/Class.mt. With no import and no library to find, the call does
// not compile, and the error spells the import.
class Point {
    public constructor() {
    }
}

Point p = new Point();
print(p.getClass());
