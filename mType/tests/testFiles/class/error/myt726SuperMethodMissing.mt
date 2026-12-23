// MYT-726: a method no ancestor has is still an error.
class Top {
    public constructor() { }
}
class Low extends Top {
    public constructor(): super() { }
    public function run(): void { super.nope(1); }
}
new Low().run();
