// MYT-651: an interface method keeps its facts however it is reached: through
// a closed view of a generic interface, and inherited by a sub-interface.
import * from "../../lib/reflect/Class.mt";

@Retention(RUNTIME)
annotation Op {
    string name = "op";
}

class Item {
    public constructor() {
    }
}

interface Source<T> {
    @Op(name = "next")
    function async next(@Op int timeout): Promise<T>;
}

interface Named {
    @Op
    function name(): string;
}

interface Labelled extends Named {
    function label(): string;
}

Method closed = Class::forName("Source<Item>").getMethod("next", 1);
print("closed async: " + closed.isAsync());
print("closed modifiers: " + closed.getModifiers());
Annotation? op = closed.getAnnotation("Op");
if (op != null) {
    print("closed annotation: " + op.getParameter("name"));
}
print("closed parameter: " + closed.getParameters()[0].hasAnnotation("Op"));

Method inherited = Class::forName("Labelled").getMethod("name", 0);
print("inherited by: " + inherited.getDeclaringClass().getName());
Annotation? onName = inherited.getAnnotation("Op");
if (onName != null) {
    print("inherited annotation: " + onName.getParameter("name"));
}

// Expected output:
// closed async: true
// closed modifiers: 97
// closed annotation: next
// closed parameter: true
// inherited by: Named
// inherited annotation: op
