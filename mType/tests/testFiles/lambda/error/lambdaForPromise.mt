// MYT-744: A promise takes no lambda.
interface Num { function run(int n): int; }
interface Two { function a(int n): int; function b(int n): int; }
interface Fn<T> { function run(T v): T; }
class Zed { public constructor() { } }

function use(Promise<Zed> promise): void { }
use(() -> new Zed());
