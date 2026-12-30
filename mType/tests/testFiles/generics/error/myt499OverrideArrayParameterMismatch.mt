// MYT-499: Pear[] is not the T[] of a Tray<Apple>.
class Apple {
}
class Pear {
}
class Tray<T> {
    public function take(T[] xs): string { return "tray"; }
}
class PearTray extends Tray<Apple> {
    public function take(Pear[] xs): string { return "pears"; }
}
print("unreachable");
