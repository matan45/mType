// MYT-744: An interface with two methods takes no lambda, in an argument either.
interface Num { function run(int n): int; }
interface Two { function a(int n): int; function b(int n): int; }
interface Fn<T> { function run(T v): T; }
class Zed { public constructor() { } }

function use(Two two): void { }
use(n -> n);
