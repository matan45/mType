// MYT-748: a void call is a statement: alone, in the branches of a
// conditional statement, as the body of a lambda whose method returns void,
// in the update of a for loop. A lambda of unknown type keeps its body too.
interface Task { function run(): void; }
interface Take { function accept(int n): void; }

class Log {
    private int lines = 0;
    public static int all = 0;
    public constructor() { }
    public function add(string text): void { this.lines++; print(text); }
    public function count(): int { return this.lines; }
    public static function tick(): void { Log::all++; }
}

class LoudLog extends Log {
    public constructor() : super() { }
    @Override
    public function add(string text): void { super.add(text + "!"); }
}

function hello(): void { print("hello"); }
function bye(): void { print("bye"); }

function choose(bool first): void {
    (first) ? hello() : bye();
}

hello();
choose(true);
choose(false);

Log log = new LoudLog();
log.add("one");
(log.count() == 1) ? log.add("two") : Log::tick();

Task task = () -> hello();
task.run();
Take take = n -> log.add("take " + n);
take.accept(3);
Task nested = () -> (log.count() > 100) ? hello() : bye();
nested.run();

int counted = 0;
Task count = () -> counted++;
count.run();
print(counted);

// Hot enough for compiled code.
function many(int n): void {
    for (int i = 0; i < n; Log::tick()) {
        (i % 2 == 0) ? Log::tick() : Log::tick();
        i++;
    }
}
many(20000);
print(Log::all);
print(log.count());

// Expected output:
// hello
// hello
// bye
// one!
// two!
// hello
// take 3!
// bye
// 1
// 40000
// 3
