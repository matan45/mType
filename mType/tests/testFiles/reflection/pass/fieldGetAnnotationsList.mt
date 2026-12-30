// MYT-538 canary for MYT-554 (fixed): Field.getAnnotations() lists a field's
// annotations (Field had no getAnnotations() and the native
// __reflect_getFieldAnnotations returned an empty array).
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Field.mt";
import * from "../../lib/reflect/Annotation.mt";

annotation Column {
    string name;
}

class Record {
    @Column(name = "id")
    public int id;

    public constructor() {
        this.id = 1;
    }
}

Field id = Class::forName("Record").getDeclaredField("id");
print("hasAnnotation(Column)=" + id.hasAnnotation("Column"));
Annotation[] all = id.getAnnotations();
print("annotation count=" + all.length);

// Expected output:
// hasAnnotation(Column)=true
// annotation count=1
