// MYT-611: a void method called through an interface cannot initialize an
// inferred local.
interface Runner {
    function go(): void;
}

class Impl implements Runner {
    public constructor() {}
    public function go(): void { }
}

function use(Runner r): int {
    x = r.go();
    return 1;
}

print(use(new Impl()));
