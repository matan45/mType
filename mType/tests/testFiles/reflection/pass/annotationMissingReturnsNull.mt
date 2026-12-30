// MYT-554: every annotation lookup that misses returns null (the natives
// return 0 and the wrappers turn it into null), on every target.
import * from "../../lib/reflect/Class.mt";

annotation Present { }

@Present
class Target {
    @Present
    public int value;

    @Present
    public constructor(@Present int v) {
        this.value = v;
    }

    @Present
    public function get(@Present int x): int {
        return x;
    }
}

Class cls = Class::forName("Target");
print("class: " + (cls.getAnnotation("Absent") == null));
print("class declared: " + (cls.getDeclaredAnnotation("Absent") == null));
print("field: " + (cls.getField("value").getAnnotation("Absent") == null));
print("method: " + (cls.getMethod("get", 1).getAnnotation("Absent") == null));
print("method parameter: " + (cls.getMethod("get", 1).getParameters()[0].getAnnotation("Absent") == null));
print("constructor: " + (cls.getConstructor(1).getAnnotation("Absent") == null));
print("constructor parameter: " + (cls.getConstructor(1).getParameters()[0].getAnnotation("Absent") == null));
Annotation? present = cls.getAnnotation("Present");
if (present != null) {
    print("meta: " + (present.getMeta("Retention") == null) + " " + present.hasMeta("Retention"));
}

// Expected output:
// class: true
// class declared: true
// field: true
// method: true
// method parameter: true
// constructor: true
// constructor parameter: true
// meta: true false
