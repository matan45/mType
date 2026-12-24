// MYT-743: a generated getter overrides the parent's; nobody can write
// @Override on it, so it is not reported (MT-W2002).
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

Base child = new Child();
print(child.getX());
