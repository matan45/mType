// MYT-652: the same through a selective import of the class.
import { ImpPerson } from "imported/ImpPerson.mt";

ImpPerson q = ImpPerson::builder().name("sel").age(9).build();
print(q.getName());
print(q.getAge());
