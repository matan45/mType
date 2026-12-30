// MYT-744: The parameter count in generic code.
interface Num { function run(int n): int; }
interface Two { function a(int n): int; function b(int n): int; }
interface Fn<T> { function run(T v): T; }
class Zed { public constructor() { } }

function <T> make(T value): Fn<T> { return () -> value; }
