// MYT-543: script code cannot construct a Field: its constructor is private
// and the check runs at compile time, so the `new` fails even though the
// function holding it is never called.
import * from "../../lib/reflect/Class.mt";

function neverCalled(): Field {
    return new Field(1, 2, "x");
}

print("Should not reach here");
