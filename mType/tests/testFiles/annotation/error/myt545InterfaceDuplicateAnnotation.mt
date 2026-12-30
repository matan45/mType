// Error: MYT-545 — the same annotation twice on one interface.
annotation Tagged {
    string label = "x";
}

@Tagged(label = "a")
@Tagged(label = "b")
interface Twice {
    function run(): void;
}

print("unreachable");
