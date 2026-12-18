// MYT-555: a program that imports lib/reflect. Class.mt's static
// initializer compares REFLECT_ABI with the engine's __reflect_abiVersion();
// the host test makes the engine report another ABI and checks that the
// program stops before its main code runs (__abiTestMainRan is the host's).
import * from "../../lib/reflect/Class.mt";

__abiTestMainRan();
print(Class::forName("Class").getName());
