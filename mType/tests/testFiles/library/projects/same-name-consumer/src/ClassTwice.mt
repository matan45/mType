// MYT-718: the program's Counter is not the library's.
class Counter {
    public static int total = 5;
    public int size = 3;
    public constructor() {}
    public function width(): int { return this.size; }
}

class App {
    public static function main(): void {
        print("program " + new Counter().width() + " " + Counter::total);
    }
}
