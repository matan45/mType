// Test Modifier class constants

import * from "../../lib/reflect/Modifier.mt";

// Test modifier constants
print("PUBLIC = " + Modifier::PUBLIC);
print("PRIVATE = " + Modifier::PRIVATE);
print("PROTECTED = " + Modifier::PROTECTED);
print("STATIC = " + Modifier::STATIC);
print("FINAL = " + Modifier::FINAL);
print("ABSTRACT = " + Modifier::ABSTRACT);
print("ASYNC = " + Modifier::ASYNC);
// MYT-546 / MYT-544: VALUE moved off ASYNC's 64.
print("SYNTHETIC = " + Modifier::SYNTHETIC);
print("VALUE = " + Modifier::VALUE);
print("INTERFACE = " + Modifier::INTERFACE);
print("isValue(ASYNC) = " + Modifier::isValue(Modifier::ASYNC));
print("isSynthetic(SYNTHETIC) = " + Modifier::isSynthetic(Modifier::SYNTHETIC));
print("isInterface(INTERFACE | ABSTRACT) = " + Modifier::isInterface(Modifier::INTERFACE | Modifier::ABSTRACT));

// Test combining modifiers
int publicStatic = Modifier::combine(Modifier::PUBLIC, Modifier::STATIC);
print("PUBLIC | STATIC = " + publicStatic);

int privateStaticFinal = Modifier::combine(Modifier::combine(Modifier::PRIVATE, Modifier::STATIC), Modifier::FINAL);
print("PRIVATE | STATIC | FINAL = " + privateStaticFinal);

// Verify the combined values are correct
print("publicStatic equals 9: " + (publicStatic == 9));
print("privateStaticFinal equals 26: " + (privateStaticFinal == 26));

print("Test passed");
