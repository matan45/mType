// MYT-744: A type parameter takes no lambda: T may be anything.
interface Num { function run(int n): int; }
interface Two { function a(int n): int; function b(int n): int; }
interface Fn<T> { function run(T v): T; }
class Zed { public constructor() { } }

function <T> make(): T { return n -> n; }
