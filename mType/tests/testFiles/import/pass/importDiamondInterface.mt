// MYT-598: the same interface file reached through several imports is one
// declaration, not a duplicate. Left.mt and Right.mt both import Named.mt,
// and this file imports all three.

import * from "./diamondIface/Left.mt";
import * from "./diamondIface/Right.mt";
import * from "./diamondIface/Named.mt";

function describe(Named thing): string { return "named " + thing.name(); }

print(describe(new LeftThing()));
print(describe(new RightThing()));

// Expected output:
// named left
// named right
