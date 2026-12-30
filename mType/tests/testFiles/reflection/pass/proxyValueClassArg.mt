// MYT-561: a value-class argument reaches the handler as a value (a copy) and
// a value-class result comes back through the proxy.
import * from "../../lib/reflect/Proxy.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

value class Point {
    public int x;
    public int y;

    public constructor(int x, int y) {
        this.x = x;
        this.y = y;
    }
}

@Proxyable
interface Mover {
    function move(Point p, int dx): Point;
}

class Shift implements InvocationHandler {
    public function invoke(Object proxy, Method method, Object[] args): Object? {
        Point p = (Point) args[0];
        int dx = (int) args[1];
        return new Point(p.x + dx, p.y * 10);
    }
}

Point start = new Point(1, 2);
Mover m = (Mover) Proxy::newProxyInstance(Class::forName("Mover"), new Shift());
Point moved = m.move(start, 5);
print(start.x + "," + start.y);
print(moved.x + "," + moved.y);
