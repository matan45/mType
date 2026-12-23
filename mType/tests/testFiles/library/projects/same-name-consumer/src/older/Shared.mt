// MYT-718: a file named as the library's src/Shared.mt, with an older version
// of its class: no limit, no label.
class Shared {
    private int size = 1;
    public constructor() {}
    public function count(): int { return this.size; }
}

class App {
    public static function main(): void { print(new Shared().count()); }
}
