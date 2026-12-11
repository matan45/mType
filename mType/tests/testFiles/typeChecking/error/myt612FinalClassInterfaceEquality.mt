// MYT-612: a final class that does not implement an interface can never be
// referenced through it, so `==` between the two is rejected.
interface Named {
    function name(): string;
}

final class Rock {
    public constructor() { }
}

class Tag implements Named {
    public constructor() { }
    public function name(): string { return "tag"; }
}

Rock r = new Rock();
Named n = new Tag();
print(r == n);
