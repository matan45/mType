// MYT-724: Object's methods are the only members of the built-in Promise.
class Done {
    public int n;
    public constructor(int n) { this.n = n; }
    public function toString(): string { return "Done " + this.n; }
}


function async make(): Promise<Done> { return new Done(1); }

Promise<Done> p = make();
p.then();
