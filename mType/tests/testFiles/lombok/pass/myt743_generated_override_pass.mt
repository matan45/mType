// MYT-743: a generated method overrides the parent's or Object's; nobody can
// write @Override on it, so it is not reported (MT-W2002).
class Base {
    protected int x;
    public constructor() { this.x = 1; }
    public function getX(): int { return this.x; }
}

@Getter
class Child extends Base {
    private int x;
    public constructor() : super() { this.x = 2; }
}

@Data
class Point { private int f = 1; }

@ToString
class Named extends Point { public string name = "n"; }

@EqualsAndHashCode
class Weighed extends Point { public int weight = 3; }

// Its equality is generated without an annotation.
class Plain extends Base { public int own = 4; }

Base child = new Child();
print(child.getX());
print(new Point().toString() + " " + new Named().toString());
print(new Point().equals(new Point()) + " " + new Weighed().equals(new Weighed()) + " " + new Plain().equals(new Plain()));
print(new Weighed().hashCode() == new Weighed().hashCode());
