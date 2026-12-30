// Test: Box<T> closed over each primitive wrapper reports the right
// type-argument name and keeps distinct handles per closed form.
// Exercises Box<Int>, Box<Float>, Box<Bool>, Box<String> in one pass.

import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Box.mt";

Class boxInt = Class::forName("Box<Int>");
Class boxFloat = Class::forName("Box<Float>");
Class boxBool = Class::forName("Box<Bool>");
Class boxString = Class::forName("Box<String>");

print("Box<Int> arg: " + boxInt.getTypeArguments()[0].getName());
print("Box<Float> arg: " + boxFloat.getTypeArguments()[0].getName());
print("Box<Bool> arg: " + boxBool.getTypeArguments()[0].getName());
print("Box<String> arg: " + boxString.getTypeArguments()[0].getName());

// Every closed form over Box shares the same raw name.
print("Int raw: " + boxInt.getRawName());
print("Float raw: " + boxFloat.getRawName());
print("Bool raw: " + boxBool.getRawName());
print("String raw: " + boxString.getRawName());

// Four distinct closed Class mirrors, one per canonical form.

print("Int!=Float: " + (boxInt != boxFloat));
print("Int!=Bool: " + (boxInt != boxBool));
print("Int!=String: " + (boxInt != boxString));
print("Float!=Bool: " + (boxFloat != boxBool));
print("Float!=String: " + (boxFloat != boxString));
print("Bool!=String: " + (boxBool != boxString));

print("Test passed");
