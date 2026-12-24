// MYT-744: A lambda in a field too.
interface Num { function run(int n): int; }
interface Two { function a(int n): int; function b(int n): int; }
interface Fn<T> { function run(T v): T; }
class Zed { public constructor() { } }

class Hold<T> {
    public Fn<T> f;
    public constructor() { this.f = v -> v.nope(); }
}
