// The bulk enumeration path, Method.getAnnotations() (MYT-554; it used to
// call the int-handle native __reflect_getMethodAnnotations directly, which
// MYT-555 removed), next to the singular Method.getAnnotation(name).

import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";
import * from "../../lib/reflect/Annotation.mt";

annotation Logged {
    string level = "info";
}

annotation Cached {
    int ttl = 60;
}

class Service {
    @Logged(level = "debug")
    @Cached(ttl = 120)
    public function hot(): void { }

    public function plain(): void { }
}

Class svc = Class::forName("Service");

Method hot = svc.getDeclaredMethod("hot", 0);
Annotation[] hotAnnotations = hot.getAnnotations();
print("hot annotation count=" + hotAnnotations.length);

Method plain = svc.getDeclaredMethod("plain", 0);
Annotation[] plainAnnotations = plain.getAnnotations();
print("plain annotation count=" + plainAnnotations.length);

print("hot.hasAnnotation(Logged)=" + hot.hasAnnotation("Logged"));
print("hot.hasAnnotation(Cached)=" + hot.hasAnnotation("Cached"));
print("hot.hasAnnotation(Missing)=" + hot.hasAnnotation("Missing"));

Annotation? logged = hot.getAnnotation("Logged");
if (logged != null) {
    print("logged.level=" + logged.getString("level"));
}
Annotation? cached = hot.getAnnotation("Cached");
if (cached != null) {
    print("cached.ttl=" + cached.getInt("ttl"));
}

print("Test passed");
