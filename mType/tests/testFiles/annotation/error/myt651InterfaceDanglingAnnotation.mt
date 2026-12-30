// Error: MYT-651 - an annotation that annotates nothing at the end of an
// interface body.
annotation Marker { }

interface Worker {
    function run(): void;
    @Marker
}

print("unreachable");
