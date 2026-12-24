// MYT-742: X is declared before its parents, so the check for unimplemented
// abstract methods stopped at M: X compiled, and calling g() did nothing.
class X extends M { }
abstract class M extends T { }
abstract class T { public abstract function g(): void; }

new X().g();
