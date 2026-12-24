// MYT-742: two imported files declare area(int); the last one used to win silently.
import * from "./myt742Functions/Area.mt";
import * from "./myt742Functions/OtherArea.mt";

print(area(3));
