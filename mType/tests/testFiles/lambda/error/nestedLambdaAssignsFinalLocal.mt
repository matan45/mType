interface Task { function run(): void; }
function f(): void {
    final int x = 1;
    Task t = () -> {
        Task inner = () -> { x = 7; };
        inner.run();
    };
    t.run();
}
f();
