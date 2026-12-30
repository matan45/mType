// MYT-651: an interface method and its parameters take annotations, as a
// class method does: stacked, before the access modifier, with arguments.
annotation Tagged {
    string label = "x";
}

annotation Marker { }

interface Repository {
    @Tagged(label = "find")
    @Marker
    public function find(@Marker @Tagged(label = "id") int id): string;

    @Marker
    function count(): int;
}

class Memory implements Repository {
    public function find(int id): string { return "item" + id; }
    public function count(): int { return 1; }
}

Repository r = new Memory();
print(r.find(7) + " " + r.count());

// Expected output:
// item7 1
