import * from "../../lib/reflect/Class.mt";

@Retention(SOURCE)
annotation Draft { }

@Retention(RUNTIME)
annotation Ready { }

annotation Plain { }

@Draft
@Ready
@Plain
class Doc { }

Class c = Class::forName("Doc");
print(c.hasAnnotation("Draft"));   // false: SOURCE is stripped at compile time
print(c.hasAnnotation("Ready"));   // true
print(c.hasAnnotation("Plain"));   // true: no @Retention is kept too
