// MYT-556: the main program cannot be unloaded (IllegalArgumentException,
// uncaught here).
import * from "../../lib/reflect/Class.mt";

Library::unload(Library::MAIN);
print("unreachable");
