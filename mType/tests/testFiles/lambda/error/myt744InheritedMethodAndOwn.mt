// MYT-744: own and inherited methods of an interface together have to be one.
interface Num { function run(int n): int; }
interface More extends Num { function stop(): void; }
More more = n -> n;
