// MYT-742: this file declares a function that an import brings too.
import * from "./myt742Functions/Area.mt";

function area(int side): int { return side; }

print(area(3));
