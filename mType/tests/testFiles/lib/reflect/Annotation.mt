// Annotation.mt - MYT-554: class Annotation lives in Class.mt with the rest of
// the reflection API (getClassValue() returns a Class, and an import cycle is
// an error). This file stays so `import * from ".../reflect/Annotation.mt"`
// keeps working.
import * from "Class.mt";
