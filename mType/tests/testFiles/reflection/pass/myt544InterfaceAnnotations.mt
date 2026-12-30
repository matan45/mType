// MYT-544 / MYT-545: an interface mirror reports the annotations on the
// interface declaration (parsed since MYT-545), as a class mirror does.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Annotation.mt";

annotation Tagged {
    string label = "x";
}

annotation Marker { }

@Tagged(label = "greeter")
@Marker
interface Greeter {
    function greet(): string;
}

interface Plain { }

Class greeter = Class::forName("Greeter");
print("count: " + greeter.getAnnotations().length);
print("has Tagged: " + greeter.hasAnnotation("Tagged"));
Annotation? tagged = greeter.getAnnotation("Tagged");
if (tagged != null) {
    print("label: " + tagged.getString("label"));
}
print("same mirror: " + (greeter.getAnnotation("Marker") == greeter.getAnnotation("Marker")));
print("plain count: " + Class::forName("Plain").getAnnotations().length);
print("plain missing is null: " + (Class::forName("Plain").getAnnotation("Tagged") == null));

// Expected output:
// count: 2
// has Tagged: true
// label: greeter
// same mirror: true
// plain count: 0
// plain missing is null: true
