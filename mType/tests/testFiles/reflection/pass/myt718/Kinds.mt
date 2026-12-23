// MYT-718: calls getClass() and imports nothing.
class Kinds {
    public static function of(Object o): string { return o.getClass().getName(); }
}
