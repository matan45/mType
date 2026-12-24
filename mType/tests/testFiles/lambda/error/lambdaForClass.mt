// MYT-744: A class takes no lambda. It compiled, and the first call failed.
interface Num { function run(int n): int; }
interface Two { function a(int n): int; function b(int n): int; }
interface Fn<T> { function run(T v): T; }
class Zed { public constructor() { } }

Zed zed = n -> 5;
