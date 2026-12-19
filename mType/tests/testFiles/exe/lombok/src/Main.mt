// MYT-652: Lombok members of a class in another file of the project.
import * from "Person.mt";

@EntryPoint
class App {
    public static function main(string[] args): void {
        Person p = Person::builder().name("ada").age(36).build();
        print("Name: " + p.getName());
        p.setAge(37);
        print("Age: " + p.getAge());
        print(p.toString());
        print("Lombok exe test passed");
    }
}
