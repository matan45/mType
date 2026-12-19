// MYT-651: a constant-expression argument of an annotation on an interface
// method is folded, as on a class method (AnnotationConstantResolver).
import * from "../../lib/reflect/Class.mt";

@Retention(RUNTIME)
annotation Limit {
    int max = 0;
    string label = "";
}

class Limits {
    public static final int BASE = 40;
}

interface Bounded {
    @Limit(max = Limits::BASE + 2, label = "lim" + "it")
    function take(int n): int;
}

Annotation? limit = Class::forName("Bounded").getMethod("take", 1).getAnnotation("Limit");
if (limit != null) {
    print("max=" + limit.getInt("max") + " label=" + limit.getParameter("label"));
}

// Expected output:
// max=42 label=limit
