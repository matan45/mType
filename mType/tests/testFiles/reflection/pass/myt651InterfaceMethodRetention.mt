// MYT-651: an interface method's annotations follow @Retention as a class
// method's do. RUNTIME and an annotation without @Retention are kept; SOURCE
// is stripped, on the method and on each parameter.
import * from "../../lib/reflect/Class.mt";

@Retention(RUNTIME)
annotation Kept {
}

@Retention(SOURCE)
annotation Dropped {
}

annotation Plain {
}

interface Store {
    @Kept
    @Dropped
    @Plain
    function put(@Kept @Dropped int key, @Dropped string value): void;
}

Method put = Class::forName("Store").getMethod("put", 2);
Annotation[] onMethod = put.getAnnotations();
print("method: " + onMethod.length);
for (int i = 0; i < onMethod.length; i = i + 1) {
    print("  " + onMethod[i].getName());
}
Parameter[] parameters = put.getParameters();
print("key: " + parameters[0].getAnnotations().length + " kept=" + parameters[0].hasAnnotation("Kept") +
      " dropped=" + parameters[0].hasAnnotation("Dropped"));
print("value: " + parameters[1].getAnnotations().length);

// Expected output:
// method: 2
//   Kept
//   Plain
// key: 1 kept=true dropped=false
// value: 0
