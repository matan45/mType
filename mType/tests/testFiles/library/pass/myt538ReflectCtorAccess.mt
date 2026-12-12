// MYT-538: constructor access as reflection reports it, from source and from
// a .mtc (LibraryTestSuite runs both). MYT-611 serializes and restores the
// access, so the .mtc run matches the source run.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Constructor.mt";

class Hidden {
    public int v;

    private constructor(int v) {
        this.v = v;
    }

    public static function make(int v): Hidden {
        return new Hidden(v);
    }
}

class Guarded {
    public int v;

    protected constructor(int v) {
        this.v = v;
    }
}

Constructor hidden = Class::forName("Hidden").getDeclaredConstructor(1);
print("Hidden private=" + hidden.isPrivate() + " public=" + hidden.isPublic());
Constructor guarded = Class::forName("Guarded").getDeclaredConstructor(1);
print("Guarded protected=" + guarded.isProtected() + " public=" + guarded.isPublic());
print("made: " + Hidden::make(5).v);

// Expected output:
// Hidden private=true public=false
// Guarded protected=true public=false
// made: 5
