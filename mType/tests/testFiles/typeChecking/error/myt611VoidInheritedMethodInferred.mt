// MYT-611: an inherited void method cannot initialize an inferred local. The
// check looked for the method under the receiver's own class only.
class Base {
    public constructor() {}
    public function quiet(): void { }
}

class Worker extends Base {
    public constructor() {}
    public function run(): int {
        x = this.quiet();
        return 1;
    }
}

print(new Worker().run());
