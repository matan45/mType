// MYT-742: a private function counts too, as a private class does.
import * from "./myt742Functions/Area.mt";
import * from "./myt742Functions/PrivateArea.mt";

print(area(3) + twice(3));
