// MYT-538 canary for MYT-544: isInterface() is true for an interface mirror.
// Today forName cannot reach the interface, and __reflect_isInterface returns
// false unconditionally.
import * from "../../lib/reflect/Class.mt";

interface Drawable {
    function draw(): void;
}

class Shape implements Drawable {
    public constructor() { }

    public function draw(): void { }
}

print("Drawable isInterface: " + Class::forName("Drawable").isInterface());
print("Shape isInterface: " + Class::forName("Shape").isInterface());

// Expected output:
// Drawable isInterface: true
// Shape isInterface: false
