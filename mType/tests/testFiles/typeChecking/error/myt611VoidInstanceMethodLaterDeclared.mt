// MYT-611: `x = this.later()` cannot infer a type when `later` returns void,
// also when `later` is declared further down the class. The check used to
// look only at methods already compiled, so this declared an untyped `x`.
class Worker {
    public constructor() {}
    public function run(): int {
        x = this.later();
        return 1;
    }
    public function later(): void { }
}

print(new Worker().run());
