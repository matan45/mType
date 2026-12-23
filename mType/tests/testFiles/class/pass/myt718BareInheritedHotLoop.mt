// MYT-718: a bare inherited call in code the JIT compiles.
abstract class Counter {
    protected int total = 0;
    public constructor() {}
    public abstract function step(): int;
    public function add(int by): void { total = total + by; }
    public function read(): int { return total; }
}

class Two extends Counter {
    public constructor() : super() {}
    public function step(): int { return 2; }
}

class Three extends Two {
    public constructor() : super() {}
    public function run(int times): int {
        for (int i = 0; i < times; i++) { add(step()); }
        return read();
    }
}

print(new Three().run(20000));
Three again = new Three();
int sum = 0;
for (int i = 0; i < 3000; i++) { sum = again.run(1); }
print(sum);
