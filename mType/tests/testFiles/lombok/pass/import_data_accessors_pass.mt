// MYT-652: a @Data class declared in an imported file has its getters, setters,
// toString and structural equals (they were missing: "Instance method 'setAge'
// not found in class 'ImpPerson'").
import * from "imported/ImpPerson.mt";
import * from "../../lib/primitives/String.mt";  // the structural equals of a string field

ImpPerson p = new ImpPerson();
p.setName("ada");
p.setAge(36);
print(p.getName());
print(p.getAge());
print(p.toString());

ImpPerson q = new ImpPerson();
q.setName("ada");
q.setAge(36);
print(p.equals(q));
q.setAge(37);
print(p.equals(q));

// Hot loop: the JIT (and OSR) call the synthesized accessors.
int total = 0;
for (int i = 0; i < 3000; i++) {
    p.setAge(i);
    total = total + p.getAge();
}
print(total);
