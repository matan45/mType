// MYT-744: The parameter count where the type arguments are not known.
interface Num { function run(int n): int; }
interface Two { function a(int n): int; function b(int n): int; }
interface Fn<T> { function run(T v): T; }
class Zed { public constructor() { } }

function <T> use(Fn<T> f, T value): T { return f.run(value); }
use<Zed>(() -> new Zed(), new Zed());
