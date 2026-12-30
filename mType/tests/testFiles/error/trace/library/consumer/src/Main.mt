// MYT-743: calls between a program and a library, whose instructions have
// numbers of their own. The library's frames and the program's alternate.
import lib "TraceLib";

class Row extends Trace {
    public constructor(int size) : super(size) {}
    @Override
    public function at(int index): int { return Trace::check(super.at(index), 40); }
}

@EntryPoint
class App {
    private static int total = 0;

    public static function main(string[] args): void {
        for (int kind = 0; kind < 5; kind++) {
            App::total = 0;
            for (int n = 1; n < 22; n++) { App::tryOne(kind, n); }
            print(App::total);
        }
    }
    private static function tryOne(int kind, int n): void {
        try {
            App::total = App::total + App::run(kind, n);
        } catch (Exception e) {
            print(e.getMessage());
            print(e.getStackTrace());
        }
    }
    private static function run(int kind, int n): int {
        if (kind == 0) { return Trace::check(n, 21); }
        if (kind == 1) { return Trace::sum(new Trace(20), 0, n); }
        if (kind == 2) { return Trace::sum(new Row(50), n, n * 2); }
        if (kind == 3) { return Trace::deep(x -> App::limited(x), 3, n); }
        return Trace::deep(x -> Trace::check(x, 21) + n, 2, n);
    }
    public static function limited(int n): int {
        if (n > 20) { throw new Exception("program: " + n); }
        return n;
    }
}
