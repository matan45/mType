// MYT-554: only @Retention(SOURCE) annotations are stripped; RUNTIME and
// annotations declared without @Retention stay visible to reflection, on
// classes, fields, methods, constructors and parameters.
import * from "../../lib/reflect/Class.mt";

@Retention(SOURCE)
annotation Draft { }

@Retention(RUNTIME)
annotation Ready { }

annotation Plain { }

@Draft
@Ready
@Plain
class Doc {
    @Draft
    @Ready
    @Plain
    public int size;

    @Draft
    @Ready
    @Plain
    public constructor(@Draft @Ready @Plain int s) {
        this.size = s;
    }

    @Draft
    @Ready
    @Plain
    public function grow(@Draft @Ready @Plain int by): int {
        return this.size + by;
    }
}

function names(Annotation[] list): string {
    string text = "";
    for (int i = 0; i < list.length; i = i + 1) {
        text = text + list[i].getName() + " ";
    }
    return text + "(" + list.length + ")";
}

Class cls = Class::forName("Doc");
print("class: " + names(cls.getAnnotations()));
print("field: " + names(cls.getField("size").getAnnotations()));
print("constructor: " + names(cls.getConstructor(1).getAnnotations()));
print("constructor parameter: " + names(cls.getConstructor(1).getParameters()[0].getAnnotations()));
print("method: " + names(cls.getMethod("grow", 1).getAnnotations()));
print("method parameter: " + names(cls.getMethod("grow", 1).getParameters()[0].getAnnotations()));

// Expected output:
// class: Ready Plain (2)
// field: Ready Plain (2)
// constructor: Ready Plain (2)
// constructor parameter: Ready Plain (2)
// method: Ready Plain (2)
// method parameter: Ready Plain (2)
