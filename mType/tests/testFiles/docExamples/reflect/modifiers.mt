import * from "../../lib/reflect/Class.mt";

abstract class Shape {
    protected static final int SIDES = 0;

    public abstract function area(): int;
}

Class c = Class::forName("Shape");
int mods = c.getDeclaredField("SIDES").getModifiers();
print(Modifier::isProtected(mods));            // true
print(Modifier::isStatic(mods));               // true
print(Modifier::isFinal(mods));                // true
print(c.isAbstract());                         // true
print(Modifier::isAbstract(c.getModifiers()));  // true
