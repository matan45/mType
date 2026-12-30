// Method.mt - MYT-546: Method lives in Class.mt with the rest of the
// reflection API (Method.getReturnType() returns a Class; an import cycle is
// an error). This file stays so `import * from ".../reflect/Method.mt"` keeps
// working.
import * from "Class.mt";
