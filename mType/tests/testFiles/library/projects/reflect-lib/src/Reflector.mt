// MYT-538: library side of the cross-library reflection canaries
// (LibraryTestSuite, "MYT-549 ..."). The consumer is ../reflect-consumer.
import * from "../../../../lib/reflect/Class.mt";
import * from "../../../../lib/reflect/Method.mt";

class Reflector {
    // Invokes target.<method>() reflectively from code of this library.
    public static function invokeNoArgs(Object target, string cls, string method): Object {
        Object[] noArgs = new Object[0];
        return Class::forName(cls).getMethod(method, 0).invoke(target, noArgs);
    }
}

class LibGreeter {
    public constructor() { }

    // The consumer cannot pass a LibGreeter where Object is expected: a class
    // of a .mtcLib does not convert to Object in the consumer's compile
    // (MYT-648).
    public static function create(): Object {
        return new LibGreeter();
    }

    public function greet(): string {
        return "lib greeter";
    }
}
