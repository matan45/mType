// MYT-545: an interface declaration takes annotations, as a class does.
// (Reflection on them is in reflection/pass/interfaceAnnotations.mt.)
annotation Tagged {
    string label = "x";
}

annotation Marker { }

@Tagged(label = "greeter")
@Marker
interface Greeter {
    function greet(): string;
}

@Marker
public interface Named {
    function name(): string;
}

class Hello implements Greeter, Named {
    public function greet(): string { return "hello"; }
    public function name(): string { return "world"; }
}

Hello h = new Hello();
print(h.greet() + " " + h.name());

// Expected output:
// hello world
