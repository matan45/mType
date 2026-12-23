// MYT-652: the ticket's repro. builder() and the @Builder companion class of a
// class declared in an imported file exist (it failed with "Static method
// 'builder' not found in class 'ImpPerson'").
import * from "imported/ImpPerson.mt";

ImpPerson q = ImpPerson::builder().name("y").age(2).build();
print(q.getName());
print(q.getAge());

ImpPersonBuilder b = ImpPerson::builder();
ImpPerson r = b.age(5).name("z").build();
print(r.toString());
