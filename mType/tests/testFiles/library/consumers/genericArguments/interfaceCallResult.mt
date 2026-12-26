// MYT-752
class Both implements LibNamed, LibSized {
    public constructor() { }
    public function name(): string { return "both"; }
    public function size(): int { return 2; }
}
class Named implements LibNamed { public constructor() { } public function name(): string { return "named"; } }
LibMaker maker = new LibHolders();
LibHolder<Both> held = maker.hold(new Named());
