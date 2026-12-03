// MYT-608: overload resolution treats a name as a type parameter only when
// the candidate or its class declares it. Two-letter classes (`Bx`, `Cy`)
// used to match as generic parameters, so h(Bx) / h(Cy) was ambiguous; a
// declared two-letter type parameter (`T1`) is still generic.
class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Bx {
    public constructor() {}
}

class Cy {
    public constructor() {}
}

function h(Bx b): string { return "Bx"; }
function h(Cy c): string { return "Cy"; }

class Router {
    public constructor() {}
    public function route(Bx b): string { return "route Bx"; }
    public function route(Cy c): string { return "route Cy"; }
    public static function <T1> pick(T1 x): string { return "T1"; }
    public static function pick(Num n): string { return "Num"; }
}

print(h(new Bx()));
print(h(new Cy()));
Router r = new Router();
print(r.route(new Bx()));
print(r.route(new Cy()));
print(Router::pick(new Num(2)));
print(Router::pick(new Tag()));

// Expected output:
// Bx
// Cy
// route Bx
// route Cy
// Num
// T1
