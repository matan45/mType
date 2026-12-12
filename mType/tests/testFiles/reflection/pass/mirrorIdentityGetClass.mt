// MYT-538 canary for MYT-543: one Class mirror per type, so == holds between
// Class::forName results and getClass() results for the same class. Today
// every call builds a new Class wrapper (Class.mt forName does `new Class`),
// so all three print false. (.equals is already true: field-by-field.)
import * from "../../lib/reflect/Class.mt";

class Point {
    public int x;

    public constructor(int x) {
        this.x = x;
    }
}

Class a = Class::forName("Point");
Class b = Class::forName("Point");
print("forName identity: " + (a == b));
Point p = new Point(1);
Class viaInstance = p.getClass();
print("getClass identity: " + (viaInstance == a));
print("getClass repeat identity: " + (p.getClass() == p.getClass()));

// Expected output:
// forName identity: true
// getClass identity: true
// getClass repeat identity: true
