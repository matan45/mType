// MYT-718: one interface and one class; the programs of ../kind-clash-consumer
// give each name to a type of the other kind.
interface Shape {
    function area(): int;
}

class Tag {
    public constructor() { }
    public function text(): string { return "library tag"; }
}

class Extra {
    public constructor() { }
}
