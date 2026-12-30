// MYT-554: Method.getAnnotations() lists a method's annotations in
// declaration order; a method without any gives an empty array.
import * from "../../lib/reflect/Class.mt";

annotation Logged { }

annotation Cached {
    int seconds = 60;
}

class Repo {
    public constructor() { }

    @Logged
    @Cached(seconds = 5)
    public function find(int id): int {
        return id;
    }

    public function plain(): int {
        return 0;
    }
}

Class cls = Class::forName("Repo");
Annotation[] found = cls.getMethod("find", 1).getAnnotations();
print("count: " + found.length);
for (int i = 0; i < found.length; i = i + 1) {
    print(found[i].getName());
}
print("seconds: " + found[1].getInt("seconds"));
print("plain: " + cls.getMethod("plain", 0).getAnnotations().length);
print("same mirror: " + (found[0] == cls.getMethod("find", 1).getAnnotation("Logged")));

// Expected output:
// count: 2
// Logged
// Cached
// seconds: 5
// plain: 0
// same mirror: true
