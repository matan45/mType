// MYT-559: JSON deserialization of a nested object graph. Since MYT-559
// JsonDeserializer takes its field tables from reflection::MemberLookup (one
// table per class per call) instead of walking the parent chain itself; the
// gate is "not slower than the walk it replaced". Medians are recorded in
// docs/bench-baseline.md.
// TARGET: ~1-3s JIT-on and --no-jit.
// teams: a Team of 40 Person objects, each with private and protected
// inherited fields, a nested Address and an int[], plus a value class.
// addresses: one small Address per call, where building the table per call
// shows most.

import * from "../lib/json/Json.mt";

class Entity {
    private int id;
    protected string tag;

    public constructor(int id, string tag) {
        this.id = id;
        this.tag = tag;
    }

    public function getId(): int {
        return this.id;
    }
}

class Address {
    public string city;
    public int zip;

    public constructor(string city, int zip) {
        this.city = city;
        this.zip = zip;
    }
}

class Person extends Entity {
    public string name;
    private int age;
    public Address home;
    public int[] scores;

    public constructor(int id, string name, int age, Address home, int[] scores) : super(id, "member") {
        this.name = name;
        this.age = age;
        this.home = home;
        this.scores = scores;
    }

    public function getAge(): int {
        return this.age;
    }
}

value class Point {
    public int x;
    public int y;

    public constructor(int x, int y) {
        this.x = x;
        this.y = y;
    }
}

class Team {
    public string name;
    public Person[] members;
    public Point origin;

    public constructor(string name, Person[] members, Point origin) {
        this.name = name;
        this.members = members;
        this.origin = origin;
    }
}

// Static methods, not top-level functions (MYT-646; see reflection_invoke_hot).
class Driver {
    public static function teams(string json, int n): int {
        int acc = 0;
        for (int i = 0; i < n; i = i + 1) {
            Team t = Json::deserializeAs(json, "Team");
            Person p = t.members[i % 40];
            acc = acc + p.getAge() + p.getId() + p.home.zip + p.scores[1] + t.origin.x;
        }
        return acc;
    }

    public static function addresses(string json, int n): int {
        int acc = 0;
        for (int i = 0; i < n; i = i + 1) {
            Address a = Json::deserializeAs(json, "Address");
            acc = acc + a.zip;
        }
        return acc;
    }
}

int MEMBERS = 40;
int TEAM_CALLS = 4000;
int ADDRESS_CALLS = 250000;

Person[] members = new Person[MEMBERS];
for (int i = 0; i < MEMBERS; i = i + 1) {
    int[] scores = [i, i + 1, i + 2];
    members[i] = new Person(i, "p" + i, 20 + i, new Address("c" + i, 1000 + i), scores);
}
string teamJson = Json::compact(new Team("blue", members, new Point(3, 4)));
string addressJson = Json::compact(new Address("x", 7));

int teamSum = Driver::teams(teamJson, TEAM_CALLS);
int addressSum = Driver::addresses(addressJson, ADDRESS_CALLS);
print("json_deserialize_hot teams=" + teamSum + " addresses=" + addressSum);
