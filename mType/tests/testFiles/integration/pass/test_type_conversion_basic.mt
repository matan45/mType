// Basic Type Conversion Test
// Tests primitive type handling with improved TypeRegistry

function testPrimitiveTypes(): void {
    print("=== Testing Primitive Types ===");

    // Test basic type assignments
    int intValue = 42;
    float floatValue = 3.14;
    bool boolValue = true;
    string stringValue = "Hello TypeRegistry!";

    print("int: " + intValue);
    print("float: " + floatValue);
    print("bool: " + boolValue);
    print("string: " + stringValue);

    // Test type conversions
    float convertedInt = intValue; // int to float conversion
    print("int to float: " + convertedInt);
}

// Test with a simple class
    class TestClass {
         int value;

        public constructor(int val) {
            this.value = val;
        }

        public function toString(): string {
            return "TestClass(" + value + ")";
        }
    }

function testObjectTypes(): void {
    print("=== Testing Object Types ===");

    TestClass obj = new TestClass(100);
    print("Custom object: " + obj.toString());
}

class NullTestClass {
        public int data;
        public constructor(int d) { this.data = d; }
    }

    NullTestClass? nullObj = null;
    print("Null object created");

    if (nullObj == null) {
        print("Null check passed");
    }

function testNullHandling(): void {
    print("=== Testing Null Handling ===");


    nullObj = new NullTestClass(50);
    // MYT-612: a global some function assigns is not narrowed (a call could
    // change it between the check and the use): check a local copy.
    NullTestClass? assigned = nullObj;
    if (assigned != null) {
        print("Object assigned: " + assigned.data);
    }
}

function main(): void {
    print("Starting Type Conversion Basic Tests...");

    testPrimitiveTypes();
    testObjectTypes();
    testNullHandling();

    print("Basic type conversion tests completed!");
}

main();