// Test: Private constructor with factory pattern
class Singleton {
    private static Singleton? instance = null;
    public int value;

    private constructor() {
        value = 42;
    }

    public static function getInstance(): Singleton {
        // MYT-608: `instance` is declared `Singleton?` and a store does not narrow
        // it, so the first call returns the new object; later calls pass the
        // guard, which narrows `instance`.
        if (instance == null) {
            Singleton created = new Singleton();  // Private constructor accessible in same class
            instance = created;
            return created;
        }
        return instance;
    }
}

Singleton s1 = Singleton::getInstance();
print(s1.value);  // Expected: 42

Singleton s2 = Singleton::getInstance();
print(s2.value);  // Expected: 42
