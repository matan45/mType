// MYT-652: an unannotated int-only class from an imported file gets structural
// equals/hashCode (MYT-274), as one declared in the using file does. The answers
// alone match the native Object fallback; reflection shows the synthesized
// methods (they were missing for an imported class).
import * from "imported/ImpPoint.mt";
import * from "../../lib/reflect/Class.mt";

ImpPoint a = new ImpPoint(1, 2);
ImpPoint b = new ImpPoint(1, 2);
ImpPoint c = new ImpPoint(2, 1);
print(a.equals(b));
print(a.equals(c));
print(a.hashCode() == b.hashCode());

Class type = Class::forName("ImpPoint");
print("equals synthetic=" + type.getDeclaredMethod("equals", 1).isSynthetic());
print("hashCode synthetic=" + type.getDeclaredMethod("hashCode", 0).isSynthetic());
