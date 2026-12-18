import * from "../../lib/reflect/Class.mt";

@Inherited
annotation Entity {
    string table = "default";
}

annotation Audited { }

@Entity(table = "base")
@Audited
class Base { }

class Child extends Base { }

Class child = Class::forName("Child");
print(child.hasAnnotation("Entity"));                // true: Entity is @Inherited
print(child.hasAnnotation("Audited"));               // false
print(child.getDeclaredAnnotations().length);        // 0: Child declares none
Annotation? entity = child.getAnnotation("Entity");
if (entity != null) {
    print(entity.getString("table"));                // base
}
