import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
class Sink {
    public function put(int i): string { return "int " + (i + 1); }
    public function put(string s): string { return "string " + s; }
    public static function drop(string s): string { return "string " + s; }
    public static function drop(int i): string { return "int " + (i + 1); }
    public function keep(Object o): string { return "Object"; }
    public function keep(int i): string { return "int " + i; }
}

function main(): void {
    Sink sink = new Sink();
    Int four = new Int(4);
    String word = new String("w");
    print(sink.put(four));
    print(sink.put(word));
    print(Sink::drop(four));
    print(Sink::drop(word));
    // A supertype comes before unboxing, as in Java.
    print(sink.keep(four));
    print(sink.keep(4));
}

main();
