// The static self-reference is fine; the instance field that creates its own
// class never ends.
class Endless {
    public static Endless inst = new Endless();
    public Endless next = new Endless();
}
print("unreachable");
