import * from "genericLibrary.mt";

// Test serialization with generic imports
function main(): void {
    print("Testing generic import serialization...");

    // Use imported utility functions (no generic functions in mType)
    GenericContainer<Int> intContainer = createIntContainer();
    GenericContainer<String> stringContainer = createStringContainer();

    // Add items
    intContainer.add(new Int(42));
    intContainer.add(new Int(84));

    stringContainer.add(new String("test"));
    stringContainer.add(new String("import"));

    // Test the containers
    print("Int container size: " + intContainer.size());
    print("String container size: " + stringContainer.size());
    // MYT-608: getFirst() returns `T?`, so its result is checked first.
    Int? firstInt = intContainer.getFirst();
    String? firstString = stringContainer.getFirst();
    if (firstInt != null && firstString != null) {
        print("First int: " + firstInt.getValue());
        print("First string: " + firstString.getValue());
    }

    // Test utility functions (type-specific since no generic functions)
    Bool containsAnswer = containsIntItem(intContainer, new Int(42));
    Bool containsTest = containsStringItem(stringContainer, new String("test"));
    Bool containsMissing = containsStringItem(stringContainer, new String("missing"));

    print("Contains 42: " + (containsAnswer.getValue() ? "true" : "false"));
    print("Contains 'test': " + (containsTest.getValue() ? "true" : "false"));
    print("Contains 'missing': " + (containsMissing.getValue() ? "true" : "false"));

    print("Generic import serialization test completed");
}

main();