// MYT-744: A returned lambda has typed parameters, as a declared one has.
interface Num { function run(int n): int; }
interface Two { function a(int n): int; function b(int n): int; }
interface Fn<T> { function run(T v): T; }
class Zed { public constructor() { } }

function <T> make(): Fn<T> { return v -> v.nope(); }
