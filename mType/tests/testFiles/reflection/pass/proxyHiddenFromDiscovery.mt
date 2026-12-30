// MYT-561: the generated class "$Proxy$Ping" is not listed by discovery
// (its name is compiler-internal) but Class.forName finds it, and it
// implements the interface.
import * from "../../lib/reflect/Proxy.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

@Proxyable
interface Ping {
    function ping(): int;
}

int listed = 0;
Library[] libraries = Library::getLoaded();
for (int i = 0; i < libraries.length; i = i + 1) {
    Class[] classes = libraries[i].getClasses();
    for (int j = 0; j < classes.length; j = j + 1) {
        if (classes[j].getName() == "$Proxy$Ping") {
            listed = listed + 1;
        }
    }
}
print("listed: " + listed);
Class proxyClass = Class::forName("$Proxy$Ping");
print(proxyClass.getName());
print(proxyClass.isInterface());
print(proxyClass.getInterfaces()[0].getName());
