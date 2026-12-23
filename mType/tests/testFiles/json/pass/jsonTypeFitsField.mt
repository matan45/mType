// "__type" may name any class that fits the declared type: the class itself, a
// subclass, an implementation of an interface, a collection.
import * from "../../lib/json/Json.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";

interface Named { function label(): string; }
class Animal implements Named { public int legs; public constructor() { this.legs = 4; } public function label(): string { return "animal" + this.legs; } }
class Dog extends Animal { public string name; public constructor() : super() { this.name = "rex"; } public function label(): string { return this.name + this.legs; } }

class Zoo {
    public Animal? animal;
    public Named? named;
    public Object? any;
    public Animal[] all;
    public List<Animal>? list;
    public constructor() { this.all = []; }
}

string dog = "{\"__type\": \"Dog\", \"legs\": 3, \"name\": \"bo\"}";
string plain = "{\"__type\": \"Animal\", \"legs\": 6}";
Zoo zoo = Json::deserializeAs("{\"animal\": " + dog + ", \"named\": " + dog + ", \"any\": " + plain +
    ", \"all\": [" + dog + ", " + plain + "], \"list\": {\"__type\": \"ArrayList\", \"__collection\": \"list\", \"elements\": [" +
    dog + "]}}", "Zoo");
Animal? a = zoo.animal;
if (a != null) { print(a.label()); }
Named? n = zoo.named;
if (n != null) { print(n.label()); }
print(zoo.any isClassOf Animal);
print(zoo.all[0].label() + " " + zoo.all[1].label());
List<Animal>? list = zoo.list;
if (list != null) { print(list.get(0).label()); }
Zoo again = Json::deserialize(Json::serialize(zoo));
print(again.all[0].label());
