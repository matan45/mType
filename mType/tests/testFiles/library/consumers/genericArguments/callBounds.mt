// MYT-43, MYT-752
class Both implements LibNamed, LibSized {
    public constructor() { }
    public function name(): string { return "both"; }
    public function size(): int { return 2; }
}
string text = libDescribe(new Both()) + libDescribe<Both>(new Both()) + new LibBoth<Both>(new Both()).join(new Both());
LibMaker maker = new LibHolders();
LibHolder<Both> held = maker.hold(new Both());
