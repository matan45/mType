// MYT-698 follow-up: causes that go round in a circle end the report at the
// first one that is there already.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Field.mt";

Exception first = new Exception("first");
Exception second = new Exception("second", first);
Exception third = new Exception("third", second);
Field cause = Class::forName("Exception").getDeclaredField("cause");
cause.setAccessible(true);
cause.set(first, second);

throw third;
