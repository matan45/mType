// MYT-718: without a getClass() call the library stays out, so its names are
// free to use. A static method, a function or an overload with arguments named
// getClass is not that call.
class Field {
    public constructor() {}
    public function area(): int { return 12; }
    public static function getClass(): string { return "mine"; }
}

interface Method {
    function run(): string;
}

function getClass(): string {
    return "a function";
}

Method m = () -> "ran";
print(new Field().area());
print(m.run());
print(Field::getClass());
print(getClass());
