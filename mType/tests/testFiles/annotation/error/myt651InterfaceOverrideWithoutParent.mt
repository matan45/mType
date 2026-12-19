// Error: MYT-651 - @Override on an interface method that no extended
// interface declares (here: a different parameter count).
interface Base {
    function run(): void;
}

interface Derived extends Base {
    @Override
    function run(int times): void;
}

print("unreachable");
