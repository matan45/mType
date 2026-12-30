// MYT-718: in a static method getClass() is the free function, so lib/reflect
// is not imported and a class named Class is allowed.
class Class {
    public constructor() {}
    public function text(): string { return "mine"; }
}

function getClass(): string { return "free"; }

class User {
    public static string shared = getClass();
    public static function ask(): string { return getClass(); }
}

print(User::ask() + User::shared + new Class().text());
