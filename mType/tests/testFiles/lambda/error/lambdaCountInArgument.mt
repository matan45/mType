// MYT-744: The parameter count was checked in a declaration only.
interface Num { function run(int n): int; }
interface Two { function a(int n): int; function b(int n): int; }
interface Fn<T> { function run(T v): T; }
class Zed { public constructor() { } }

function use(Num num): void { }
use(() -> 5);
