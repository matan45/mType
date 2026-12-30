// Library.mt - MYT-556: class Library lives in Class.mt with the rest of the
// reflection API (Class.getLibrary() returns a Library and Library lists
// Classes; an import cycle is an error). This file stays so
// `import * from ".../reflect/Library.mt"` keeps working.
import * from "Class.mt";
