// MYT-554: a class annotation whose type is declared @Inherited is seen on
// subclasses (getAnnotation, hasAnnotation, getAnnotations), nearest
// superclass first; a class's own annotation of the same type wins.
// getDeclaredAnnotations() / getDeclaredAnnotation() see only the class's own.
import * from "../../lib/reflect/Class.mt";

@Inherited
annotation Entity {
    string table = "default";
}

annotation Audited { }

@Entity(table = "base")
@Audited
class Base { }

class Mid extends Base { }

@Entity(table = "leaf")
class Leaf extends Mid { }

Class base = Class::forName("Base");
Class mid = Class::forName("Mid");
Class leaf = Class::forName("Leaf");

print("Mid has Entity: " + mid.hasAnnotation("Entity"));
Annotation? fromMid = mid.getAnnotation("Entity");
if (fromMid != null) {
    print("Mid sees table: " + fromMid.getString("table"));
    print("same mirror as Base's: " + (fromMid == base.getAnnotation("Entity")));
}
print("Mid has Audited: " + mid.hasAnnotation("Audited"));
print("Mid annotations: " + mid.getAnnotations().length);
print("Mid declared annotations: " + mid.getDeclaredAnnotations().length);
print("Mid declared Entity is null: " + (mid.getDeclaredAnnotation("Entity") == null));

Annotation? fromLeaf = leaf.getAnnotation("Entity");
if (fromLeaf != null) {
    print("Leaf's own wins: " + fromLeaf.getString("table"));
}
Annotation[] leafAll = leaf.getAnnotations();
print("Leaf annotations: " + leafAll.length + " " + leafAll[0].getName());
print("Base annotations: " + base.getAnnotations().length + ", declared: " + base.getDeclaredAnnotations().length);

// Expected output:
// Mid has Entity: true
// Mid sees table: base
// same mirror as Base's: true
// Mid has Audited: false
// Mid annotations: 1
// Mid declared annotations: 0
// Mid declared Entity is null: true
// Leaf's own wins: leaf
// Leaf annotations: 1 Entity
// Base annotations: 2, declared: 2
