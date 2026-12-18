// MYT-554: Annotation.getName() returns the annotation's name on every
// target, and for a meta-annotation read through getMeta().
import * from "../../lib/reflect/Class.mt";

@Retention(RUNTIME)
annotation Tag {
    string value = "";
}

annotation Marker { }

@Tag
class Service {
    @Marker
    public int count;

    @Marker
    public constructor(@Tag int start) {
        this.count = start;
    }

    @Tag
    public function run(@Marker int times): int {
        return times;
    }
}

Class cls = Class::forName("Service");
Annotation? onClass = cls.getAnnotation("Tag");
if (onClass != null) {
    print("class: " + onClass.getName());
    Annotation? meta = onClass.getMeta("Retention");
    if (meta != null) {
        print("meta: " + meta.getName());
    }
}
print("field: " + cls.getField("count").getAnnotations()[0].getName());
Method run = cls.getMethod("run", 1);
print("method: " + run.getAnnotations()[0].getName());
print("method parameter: " + run.getParameters()[0].getAnnotations()[0].getName());
Constructor ctor = cls.getConstructor(1);
print("constructor: " + ctor.getAnnotations()[0].getName());
print("constructor parameter: " + ctor.getParameters()[0].getAnnotations()[0].getName());

// Expected output:
// class: Tag
// meta: Retention
// field: Marker
// method: Tag
// method parameter: Marker
// constructor: Marker
// constructor parameter: Tag
