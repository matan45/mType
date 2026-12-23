// MYT-718: functions may share a name with a library's. The program's calls go
// to its own function when it accepts the arguments (pick(1): an int is a
// float, though the library's pick(int) is closer), else to the library's;
// each library's calls go to the libraries', whatever the program declares.
import lib "SameNameLib";
import lib "SameNameSecondLib";

// Called before the program's kind is registered: typed by the program's.
function later(): int { int five = kind("a"); return five + 1; }

function helper(int a): string { return "program helper"; }
function pick(float a): string { return "program pick float"; }
// Reached over two steps: StrictLibRule extends LibRule, which implements Rule.
function judge(Rule rule): string { return "program judge"; }
function kind(string a): int { return 5; }
function step(int a): int {
    int r = a;
    for (int i = 0; i < 40; i++) {
        if (r % 7 == 3) { r = r + 2; } else { r = r + 1; }
        if (r > 1000000) { r = 0; }
    }
    return 100;
}
// No loop of its own: step is compiled as a function, not inlined in a loop.
function once(): int { return step(1); }

@EntryPoint
class App {
    public static function main(string[] args): void {
        print(helper(1) + ", " + pick(1) + ", " + pick("a") + ", " + later());
        print(judge(new StrictLibRule()));
        print(LibUser::calls());
        print(SecondUser::calls());
        // Both sides hot: compiled code is found by program and name.
        print(App::steps(3000) + " " + LibUser::once() + " " + LibUser::steps(3000) + " " + App::steps(3000));
    }

    public static function steps(int n): int {
        int sum = 0;
        for (int i = 0; i < n; i++) { sum = sum + once(); }
        return sum;
    }
}
