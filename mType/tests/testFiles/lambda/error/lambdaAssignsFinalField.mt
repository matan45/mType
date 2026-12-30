value class P { public int x = 0; public constructor() {} }
interface Task { function run(): void; }
function f(): void {
    final P p = new P();
    Task t = () -> { p.x = 7; };
    t.run();
}
f();
