// MYT-559: deserializing fills private and protected fields declared in a
// superclass as well as the class's own (JSON ignores access modifiers).

import * from "../../lib/json/Json.mt";

class Entity {
    private int id;
    protected string tag;

    public constructor(int id, string tag) {
        this.id = id;
        this.tag = tag;
    }

    public function getId(): int { return this.id; }
    public function getTag(): string { return this.tag; }
}

class Person extends Entity {
    private int age;
    public string name;

    public constructor(int id, string tag, int age, string name) : super(id, tag) {
        this.age = age;
        this.name = name;
    }

    public function getAge(): int { return this.age; }
}

Person p = new Person(7, "staff", 41, "Ada");
string json = Json::serialize(p);
print(json);

Person back = Json::deserializeAs(json, "Person");
print(back.getId());
print(back.getTag());
print(back.getAge());
print(back.name);
