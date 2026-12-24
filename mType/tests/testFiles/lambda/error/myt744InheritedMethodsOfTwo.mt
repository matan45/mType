// MYT-744: own and inherited methods of an interface together have to be one.
interface Num { function run(int n): int; }
interface Other { function stop(): void; }
interface Both extends Num, Other { }
function use(Both b): void { }
use(n -> n);
