// Test Class.forName functionality

import * from "../../lib/reflect/Class.mt";

class SimpleClass {
    public int value;

    public constructor() {
        this.value = 42;
    }
}

// Get Class object using forName
Class simpleClass = Class::forName("SimpleClass");

// Verify class name
print("Class name: " + simpleClass.getName());
print("Simple name: " + simpleClass.getSimpleName());

// One canonical mirror per type (MYT-543): a second lookup is the same object
print("Same mirror: " + (simpleClass == Class::forName("SimpleClass")));

print("Test passed");
