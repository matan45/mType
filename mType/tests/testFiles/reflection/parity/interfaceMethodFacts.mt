// MYT-548 canary, fixed by MYT-651: reflection on an interface method reports
// its async flag (with the ASYNC modifier bit), its own annotations (with the
// defaults a use leaves out filled in) and its parameters' annotations. The
// suite runs this from source and through a .mtc (bytecode format v20).
import * from "../../lib/reflect/Class.mt";

@Retention(RUNTIME)
annotation IfMark {
    string why = "x";
}

class IfDone {
    public constructor() {
    }
}

interface IfWorker {
    @IfMark
    function work(@IfMark(why = "count") int n): int;
    function async later(): Promise<IfDone>;
}

Class worker = Class::forName("IfWorker");
Method work = worker.getMethod("work", 1);
Parameter[] parameters = work.getParameters();
print("parameter annotated: " + parameters[0].hasAnnotation("IfMark"));
Annotation? onParameter = parameters[0].getAnnotation("IfMark");
if (onParameter != null) {
    print("parameter why: " + onParameter.getParameter("why"));
}
Method later = worker.getMethod("later", 0);
print("later async: " + later.isAsync());
print("later modifiers: " + later.getModifiers());
print("work async: " + work.isAsync());
print("work annotations: " + work.getAnnotations().length);
Annotation? onMethod = work.getAnnotation("IfMark");
if (onMethod != null) {
    print("work why: " + onMethod.getParameter("why"));
}

// Expected output:
// parameter annotated: true
// parameter why: count
// later async: true
// later modifiers: 97
// work async: false
// work annotations: 1
// work why: x
