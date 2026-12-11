// MYT-611: a bare `later()` inside an instance method is `this.later()`, so a
// void `later` cannot initialize an inferred local. A bare instance call was
// never seen as a void call, wherever the method was declared.
class Worker {
    public constructor() {}
    public function later(): void { }
    public function run(): int {
        x = later();
        return 1;
    }
}

print(new Worker().run());
