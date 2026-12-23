// MYT-718: another Counter than same-name-lib's.
class Counter {
    public int only = 2;
    public constructor() {}
}

class OtherUser {
    public static function use(): int { return new Counter().only; }
}
