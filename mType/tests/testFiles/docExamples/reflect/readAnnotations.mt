import * from "../../lib/reflect/Class.mt";

annotation Timeout {
    int ms = 1000;
}

annotation Column {
    string name;
}

class Service {
    @Column(name = "id")
    public int id;

    public constructor() {
        this.id = 0;
    }

    @Timeout(ms = 50)
    public function ping(): int {
        return this.id;
    }
}

Class c = Class::forName("Service");
Annotation? timeout = c.getMethod("ping", 0).getAnnotation("Timeout");
if (timeout != null) {
    print(timeout.getName() + " " + timeout.getInt("ms"));   // Timeout 50
}
Annotation[] onId = c.getField("id").getAnnotations();
print(onId[0].getString("name"));                            // id
print(c.getAnnotation("Timeout") == null);                   // true: absent is null
