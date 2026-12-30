// Error: MYT-651 - an annotation on an interface method leaves out a
// parameter that has no default.
annotation Named {
    string label;
}

interface Worker {
    @Named
    function run(): void;
}

print("unreachable");
