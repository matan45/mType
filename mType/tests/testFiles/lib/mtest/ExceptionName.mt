// Shared helper — the runtime class name of an Exception instance.
//
// Wrapped as a static-method holder (rather than a top-level function) so
// the barrel import + consumer-file imports don't produce a duplicate
// function-signature error.
//
// MYT-547: getClass() answers every value with its runtime Class, so the name
// is the thrown object's own class. (It used to be parsed out of toString()'s
// `<ClassName>: <message>` convention, which named the nearest ancestor that
// overrides toString for a subclass that does not.)
import * from "../exceptions/Exception.mt";
import * from "../reflect/Class.mt";

public class ExceptionName {
    public static function of(Exception e): string {
        return e.getClass().getName();
    }

    // Whether `e` is what `expectedName` expects: an instance of the class
    // of that name or of a subclass, as JUnit's expected= and assertThrows
    // match (the toString parsing above used to accept a subclass only when
    // it did not override toString). The exact name when no class of that
    // name is loaded.
    public static function matches(Exception e, string expectedName): bool {
        if (ExceptionName::of(e) == expectedName) {
            return true;
        }
        try {
            return Class::forName(expectedName).isInstance(e);
        } catch (ClassNotFoundException missing) {
            return false;
        }
    }
}
