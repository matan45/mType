// Parameter.mt - MYT-546: Parameter lives in Class.mt with the rest of the
// reflection API (Parameter.getType() returns a Class; an import cycle is an
// error). This file stays so `import * from ".../reflect/Parameter.mt"` keeps
// working.
import * from "Class.mt";
