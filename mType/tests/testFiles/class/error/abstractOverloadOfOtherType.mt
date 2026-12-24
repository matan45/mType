// MYT-742: Dot compiled, and put("a") on a Sink ran its put(int) with a string.
abstract class Sink {
    public abstract function put(int x): string;
    public abstract function put(string x): string;
}
class Dot extends Sink {
    public function put(int x): string { return "int " + x; }
}
Sink sink = new Dot();
print(sink.put("a"));
