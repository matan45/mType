import * from "../../lib/reflect/Class.mt";

annotation NotEmpty { }

class Label { }

class Greeter {
    public function greet(@NotEmpty string name, Label? label): string {
        return name;
    }
}

Method greet = Class::forName("Greeter").getMethod("greet", 2);
for (Parameter p : greet.getParameters()) {
    print(p.getIndex() + " " + p.getName() + ": " + p.getTypeName() + " nullable=" + p.isNullable() +
          " annotations=" + p.getAnnotations().length);
}
// 0 name: string nullable=false annotations=1
// 1 label: Label nullable=true annotations=0
