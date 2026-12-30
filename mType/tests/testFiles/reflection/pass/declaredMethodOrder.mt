// MYT-538 pin: getDeclaredMethods() order today. Instance methods come first,
// grouped by name in the order each name first appears (overloads next to
// each other, in declaration order), then static methods the same way.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";

class Ordered {
    public function zeta(): void { }
    public static function alpha(): void { }
    public function mid(int x): void { }
    public function zeta(int x): void { }
    private function beta(): void { }
}

Method[] methods = Class::forName("Ordered").getDeclaredMethods();
print("count: " + methods.length);
for (int i = 0; i < methods.length; i = i + 1) {
    Method m = methods[i];
    print(m.getName() + "/" + m.getParameterCount() + " static=" + m.isStatic());
}

// Expected output:
// count: 5
// zeta/0 static=false
// zeta/1 static=false
// mid/1 static=false
// beta/0 static=false
// alpha/0 static=true
