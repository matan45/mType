// MYT-538 canary for MYT-544: Class::forName finds interfaces. Today it
// searches the class registry only and throws "Class not found: Drawable".
import * from "../../lib/reflect/Class.mt";

interface Drawable {
    function draw(): void;
}

class Shape implements Drawable {
    public constructor() { }

    public function draw(): void { }
}

print("name: " + Class::forName("Drawable").getName());

// Expected output:
// name: Drawable
