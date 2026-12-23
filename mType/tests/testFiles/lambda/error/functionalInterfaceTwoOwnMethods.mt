// equals(int) is not Object's method, so the interface has two of its own.
interface Two {
    function run(int a): int;
    function equals(int a): bool;
}
Two two = a -> 1;
