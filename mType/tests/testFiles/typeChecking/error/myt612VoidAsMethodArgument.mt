// MYT-612: a call to a void function or method has no value; using one where
// a value is needed is a compile error (it compiled and produced null).
class Worker {
    public constructor() { }
    public function quiet(): void { }
    public function take(int v): int { return v; }
    public function run(): int { return this.take(this.quiet()); }
}

print(new Worker().run());
