// Error: MYT-651 - the same annotation twice on one interface method.
annotation Tagged {
    string label = "x";
}

interface Worker {
    @Tagged(label = "a")
    @Tagged(label = "b")
    function run(): void;
}

print("unreachable");
