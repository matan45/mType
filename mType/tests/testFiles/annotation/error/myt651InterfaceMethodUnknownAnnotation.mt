// Error: MYT-651 - an unknown annotation on an interface method.
interface Worker {
    @Nope
    function run(): void;
}

print("unreachable");
