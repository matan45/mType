// MYT-554: the annotation API in a loop long enough for OSR and the JIT:
// the same names, counts and toObject identity in both tiers.
import * from "../../lib/reflect/Class.mt";

@Inherited
annotation Entity {
    int version = 1;
}

annotation Column { }

@Entity(version = 3)
class Base {
    @Column
    public int id;

    public constructor() {
        this.id = 0;
    }
}

class Child extends Base {
    public constructor() : super() { }
}

Class child = Class::forName("Child");
Field id = Class::forName("Base").getField("id");
Annotation? entity = child.getAnnotation("Entity");
int total = 0;
int same = 0;
if (entity != null) {
    Object first = entity.toObject();
    for (int i = 0; i < 3000; i = i + 1) {
        total = total + child.getAnnotations().length + id.getAnnotations().length;
        total = total + entity.getInt("version");
        if (entity.getName() == "Entity") {
            total = total + 6;
        }
        if (entity.toObject() == first) {
            same = same + 1;
        }
    }
}
print("total: " + total);
print("same object: " + same);

// Expected output:
// total: 33000
// same object: 3000
