// MYT-554: @Inherited is only for annotation declarations (@Target([ANNOTATION]));
// on a class it is a compile-time error.
import * from "../../lib/reflect/Class.mt";

@Inherited
class Wrong { }

print("FAIL: compiled");

// Expected error: Annotation '@Inherited' cannot be applied to a CLASS
