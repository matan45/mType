// Error: MYT-651 - the same annotation twice on one interface method parameter.
annotation Tagged {
    string label = "x";
}

interface Worker {
    function run(@Tagged(label = "a") @Tagged(label = "b") int times): void;
}

print("unreachable");
