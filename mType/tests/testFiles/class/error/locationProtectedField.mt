class Box { protected int q; public constructor() { this.q = 1; } }
class Other {
    public constructor() {}
    public function look(Box b): int {
        return b.q; // here
    }
}
print(new Other().look(new Box()));
