interface Op {
    function equals(Object other): bool;
    function run(int a): int;
}
Op op = (a, b) -> 1;
