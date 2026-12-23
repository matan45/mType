// MYT-724: a promise is an Object and nothing else; a forgotten await is still
// an error wherever a class is expected.
class Done {
    public int n;
    public constructor(int n) { this.n = n; }
    public function toString(): string { return "Done " + this.n; }
}


function async make(): Promise<Done> { return new Done(1); }

Done d = make();
