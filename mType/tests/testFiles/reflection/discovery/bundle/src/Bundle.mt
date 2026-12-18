// MYT-556 (host tests, ReflectionTestSuite_Discovery.cpp): a library that
// imports lib/reflect, so the .mtcLib bundles Class and the rest of the
// reflection API. A program that loads it has registered its own Class
// first: unloading the library must leave that one.
import * from "reflect/Class.mt";

class Probe {
    public constructor() { }

    public function kind(): string {
        return Class::forName("Probe").getName();
    }
}
