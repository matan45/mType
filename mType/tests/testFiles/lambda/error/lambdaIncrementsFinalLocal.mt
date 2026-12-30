interface Task { function run(): void; }
function f(): void {
    final int x = 1;
    Task t = () -> { x++; };
    t.run();
}
f();
