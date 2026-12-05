// MYT-598: two modules declare an interface with the same name and one file
// imports both. The second declaration is reported, like a duplicate class.
// It used to be skipped silently: `Square` was then checked against the first
// `Shape` only, so it compiled without `corners()`.

import * from "./diamondConflict/IfaceB.mt";
import * from "./diamondConflict/IfaceC.mt";

class Square implements Shape {
    public function area(): int { return 4; }
}

print(new Square().area());

// Expected error: Duplicate interface declaration: 'Shape' has already been
// declared as an interface
