// MYT-718: a static method has no object to ask.
class User {
    public static function ask(): string { return getClass().getName(); }
}

print(User::ask());
