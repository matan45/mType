// MYT-742: one file through two imports declares its functions once, and
// overloads may come from different files.
import * from "./myt742/Room.mt";
import * from "./myt742/Area.mt";

function area(string side): int { return -1; }

print(area(3));
print(area(3, 4));
print(area("3"));
print(room(3));

// Expected output:
// 9
// 12
// -1
// 12
