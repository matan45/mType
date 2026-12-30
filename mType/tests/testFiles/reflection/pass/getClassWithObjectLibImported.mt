// MYT-538 canary for MYT-547: obj.getClass() returns the runtime class also
// when lib/Object.mt is imported. Today lib/Object.mt declares
// `getClass(): string` returning "Object", and its body wins over the native
// getClass path (which runs only when the method has no bytecode).
import * from "../../lib/Object.mt";
import * from "../../lib/reflect/Class.mt";

class Point {
    public int x;

    public constructor(int x) {
        this.x = x;
    }
}

Point p = new Point(1);
Class c = p.getClass();
print("runtime class: " + c.getName());

// Expected output:
// runtime class: Point
