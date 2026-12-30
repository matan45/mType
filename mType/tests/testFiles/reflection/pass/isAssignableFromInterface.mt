// MYT-538 canary for MYT-544: isAssignableFrom follows implemented interfaces.
// Today forName cannot reach the interface, and isAssignableFrom walks
// superclasses only.
import * from "../../lib/reflect/Class.mt";

interface Drawable {
    function draw(): void;
}

class Shape implements Drawable {
    public constructor() { }

    public function draw(): void { }
}

Class d = Class::forName("Drawable");
Class s = Class::forName("Shape");
print("Drawable from Shape: " + d.isAssignableFrom(s));
print("Shape from Drawable: " + s.isAssignableFrom(d));

// Expected output:
// Drawable from Shape: true
// Shape from Drawable: false
