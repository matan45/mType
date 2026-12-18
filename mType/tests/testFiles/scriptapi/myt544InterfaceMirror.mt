// MYT-544: interface mirrors for ScriptApiNativeTestSuite's lifecycle tests
// (an interface mirror must not outlive its interface).
import * from "../lib/reflect/Class.mt";

interface Drawable {
    function draw(): int;
}

interface Gone { }

class Pen implements Drawable {
    public function draw(): int { return 1; }
}

// MYT-555: the mirrors; the host reads their raw ids.
function drawableClass(): Class {
    Class drawable = Class::forName("Drawable");
    // The method mirror too: it is declared by the interface.
    Method draw = drawable.getMethod("draw", 0);
    return drawable;
}

function goneClass(): Class {
    return Class::forName("Gone");
}
