// MYT-718: the program's Rule is not the library's.
interface Rule {
    function check(int a): string;
    function name(): string;
}

class AppRule implements Rule {
    public constructor() {}
    public function check(int a): string { return "program rule"; }
    public function name(): string { return "program name"; }
}

class App {
    public static function main(): void {
        Rule rule = new AppRule();
        print(rule.check(1) + " " + rule.name());
    }
}
