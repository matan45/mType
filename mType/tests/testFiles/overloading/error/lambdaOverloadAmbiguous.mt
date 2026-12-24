// MYT-744: two interfaces with as many parameters: only a cast can choose.
interface Num { function run(int n): int; }
interface Other { function other(int n): int; }
function go(Num f): void { }
function go(Other f): void { }

go((Num) (x -> x));
go(x -> x);
