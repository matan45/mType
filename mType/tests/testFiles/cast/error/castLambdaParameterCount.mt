// MYT-744: the interface's method has one parameter.
interface Num { function run(int n): int; }
Num num = (Num) (() -> 5);
