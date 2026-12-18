import * from "../../lib/reflect/Class.mt";

class Base {
    public function hello(): string {
        return "base";
    }
}

class Service extends Base {
    private int calls;

    public function ping(): int {
        return 1;
    }

    private function reset(): void {
        this.calls = 0;
    }
}

Class c = Class::forName("Service");
Method[] own = c.getDeclaredMethods();
for (Method m : own) {
    print(m.getName() + " public=" + m.isPublic());   // ping public=true, then reset public=false
}
Method hello = c.getMethod("hello", 0);
print(hello.getDeclaringClass().getName());          // Base: an inherited public method
