// MYT-498: inherited fields of generic ancestors at depth 2 and 3, read by
// their bare names. T of C is X through B<T> extends C<T> and A extends B<X>.
class Engine {
    public function start(): string { return "vroom"; }
}

class C<T> {
    protected T deep;
    protected int level;
    public constructor(T d) { this.deep = d; this.level = 3; }
}

class B<T> extends C<T> {
    protected string tag;
    public constructor(T d): super(d) { this.tag = "b"; }
}

class A extends B<Engine> {
    public constructor(Engine e): super(e) {}
    public function go(): string { return deep.start() + " " + tag + " " + level; }
}

print(new A(new Engine()).go());

// Expected output:
// vroom b 3
