// MYT-652: @ToString, @NoArgsConstructor and @AllArgsConstructor of a class
// declared in an imported file.
import * from "imported/ImpCtorBox.mt";

ImpCtorBox empty = new ImpCtorBox();
ImpCtorBox full = new ImpCtorBox("crate", 3);
print(empty.toString());
print(full.toString());
