// MYT-43
class Both implements LibNamed, LibSized {
    public constructor() { }
    public function name(): string { return "both"; }
    public function size(): int { return 2; }
}
class Named implements LibNamed { public constructor() { } public function name(): string { return "named"; } }
string text = new LibBoth<Both>(new Both()).join<Named>(new Named());
