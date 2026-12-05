// MYT-578: Collectors::groupingBy with a user-class key (script-backed map).
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/stream/Collectors.mt";

class Dept {
    public string name;
    constructor(string name) { this.name = name; }
    public function hashCode(): int { return strLength(this.name); }
    public function equals(Dept other): bool { return this.name == other.name; }
}

class Emp {
    public string name;
    public Dept dept;
    constructor(string name, Dept dept) { this.name = name; this.dept = dept; }
    public function toString(): string { return this.name; }
}

Dept eng = new Dept("eng");
Dept ops = new Dept("ops");
Emp[] staff = [new Emp("ann", eng), new Emp("bo", ops), new Emp("cy", eng), new Emp("di", new Dept("ops"))];
Map<Dept, List<Emp>> byDept = Streams::of<Emp>(staff).collect(Collectors::groupingBy<Emp, Dept>(e -> e.dept));
print("groups " + byDept.size() + ", eng " + byDept.get(new Dept("eng")).toString() + ", ops " + byDept.get(new Dept("ops")).toString());

// Expected output:
// groups 2, eng [ann, cy], ops [bo, di]
