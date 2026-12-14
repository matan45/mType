// Constructor.mt - MYT-546: Constructor lives in Class.mt with the rest of
// the reflection API (Constructor.getParameterTypes() returns Class[]; an
// import cycle is an error). This file stays so
// `import * from ".../reflect/Constructor.mt"` keeps working.
import * from "Class.mt";
