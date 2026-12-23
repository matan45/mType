// MYT-538: main-program side of the cross-library reflection canaries
// (LibraryTestSuite, "MYT-549 ..."). Class and Method come from ReflectLib,
// which imports them; this program does not import them a second time.
import lib "ReflectLib";
import * from "../../../../lib/primitives/Int.mt";
import * from "../../../../lib/primitives/String.mt";

class MainGreeter {
    public constructor() { }

    public function greet(): string {
        return "main greeter";
    }
}

// MYT-719: classes of this program that extend library classes.
class MainChild extends LibGreeter {
    public constructor() : super() { }

    public function greet(): string {
        return "main child of " + super.greet();
    }
}

class MainCounter extends LibCounter {
    public constructor(int start) : super(start) { }
}

// MYT-726: the default equals of a class of this
// program covers the fields it inherits from a library class.
class MainNote extends LibText {
    public int page;
    public constructor(string text, int page) : super(text) { this.page = page; }
}

class MainMark extends LibTag {
    public string mark;
    public constructor(int id, string mark) : super(id) { this.mark = mark; }
}

class MainRule extends LibRule {
    public constructor(string rule) : super(rule) { }
}

@EntryPoint
class App {
    public static function main(string[] args): void {
        App::libCallsMain();
        App::mainCallsLib();
        App::mainConstructsLib();
        App::mainCallsLibStatic();
        App::libTargetCatches();
        App::libClassIsObject();
        App::libObjectAsParam();
        App::libObjectInContainers();
        App::libKindsAreObject();
        App::promiseAsLibObject();
        App::mainSubclassOfLib();
        App::mainSubclassEquality();
    }

    // MYT-724: a promise of this program where the library takes an Object.
    public static function promiseAsLibObject(): void {
        print("m: " + LibDescriber::describe(App::answer()));
    }

    public static function async answer(): Promise<LibGreeter> {
        return new LibGreeter();
    }

    // MYT-726: see MainNote.
    public static function mainSubclassEquality(): void {
        MainNote note = new MainNote("a", 1);
        MainMark mark = new MainMark(1, "a");
        print("n: " + note.equals(new MainNote("a", 1)) + " " + note.equals(new MainNote("b", 1))
            + " " + note.equals(new MainNote("a", 2))
            + " / " + mark.equals(new MainMark(1, "a")) + " " + mark.equals(new MainMark(2, "a"))
            + " " + mark.equals(new MainMark(1, "b"))
            + " / " + new MainRule("a").equals(new MainRule("b")));
    }

    // Code of the library invokes a method of this program.
    public static function libCallsMain(): void {
        print("c: " + Reflector::invokeNoArgs(new MainGreeter(), "MainGreeter", "greet"));
    }

    // Code of this program invokes a method of the library.
    public static function mainCallsLib(): void {
        Object[] noArgs = new Object[0];
        print("d: " + Class::forName("LibGreeter").getMethod("greet", 0).invoke(new LibGreeter(), noArgs));
    }

    // MYT-721: which constructor of a library class runs.
    public static function mainPicksLibConstructor(): void {
        LibBase hidden = new LibDerived();
        print("m: " + new LibChoice(new LibDerived()).ran + " / " + new LibChoice(hidden).ran +
              " / " + new LibChoice(3).ran);
    }

    // MYT-549: a library class's constructor runs its bytecode.
    public static function mainConstructsLib(): void {
        Constructor ctor = Class::forName("LibCounter").getConstructor(1);
        Object[] ctorArgs = new Object[1];
        ctorArgs[0] = new Int(41);
        Object counter = ctor.newInstance(ctorArgs);
        Object[] noArgs = new Object[0];
        print("e: " + Class::forName("LibCounter").getMethod("value", 0).invoke(counter, noArgs));
    }

    // MYT-549: a static method of the library.
    public static function mainCallsLibStatic(): void {
        Method shout = Class::forName("LibGreeter").getMethod("shout", 1);
        Object[] shoutArgs = new Object[1];
        shoutArgs[0] = new String("hey");
        Object loud = shout.invoke(null, shoutArgs);
        print("f: " + loud);
    }

    // MYT-549: an exception thrown and caught inside the library target.
    public static function libTargetCatches(): void {
        Method divide = Class::forName("LibThrower").getMethod("safeDivide", 2);
        Object thrower = Class::forName("LibThrower").getConstructor(0).newInstance(new Object[0]);
        Object[] divArgs = new Object[2];
        divArgs[0] = new Int(7);
        divArgs[1] = new Int(0);
        Object caught = divide.invoke(thrower, divArgs);
        divArgs[1] = new Int(7);
        Object ok = divide.invoke(thrower, divArgs);
        print("g: " + caught + " / " + ok);
    }

    // MYT-648 (fixed with MYT-548's loader fix: a library class with no
    // recorded parent gets the implicit Object): a class of the library
    // converts to Object in this program's compile.
    public static function libClassIsObject(): void {
        Object greeter = new LibGreeter();
        print("h: " + Class::forName("LibGreeter").isInstance(greeter));
    }

    // MYT-648: a library object passed where Object is expected: the
    // parameter of Method.invoke (the ticket's second repro) and of a method
    // of this program.
    public static function libObjectAsParam(): void {
        Object[] noArgs = new Object[0];
        Method greet = Class::forName("LibGreeter").getMethod("greet", 0);
        print("i: " + greet.invoke(new LibGreeter(), noArgs) + " / " + App::describe(new LibGreeter()));
    }

    public static function describe(Object o): string {
        if (Class::forName("LibGreeter").isInstance(o)) {
            return "an Object parameter";
        }
        return "FAIL";
    }

    // MYT-648: a library object stored in an Object[] slot and an Object[]
    // literal, and returned from a method typed Object.
    public static function libObjectInContainers(): void {
        Object[] slots = new Object[1];
        slots[0] = new LibGreeter();
        Object[] literal = [new LibGreeter(), new LibCounter(1)];
        Object returned = App::makeObject();
        Class cls = Class::forName("LibGreeter");
        print("j: " + cls.isInstance(slots[0]) + " " + cls.isInstance(literal[0]) + " " + cls.isInstance(returned));
    }

    public static function makeObject(): Object {
        return new LibGreeter();
    }

    // MYT-648: an abstract base, a generic class, a value class and a
    // subclass of the library each convert to Object.
    public static function libKindsAreObject(): void {
        Object square = new LibSquare(3);
        Object box = new LibBox<LibGreeter>(new LibGreeter());
        Object point = new LibPoint(1, 2);
        Object child = new LibChild();
        LibShape shape = new LibSquare(2);
        Object widened = shape;
        print("k: " + Class::forName("LibShape").isInstance(square) + " " + Class::forName("LibBox").isInstance(box)
            + " " + Class::forName("LibPoint").isInstance(point) + " " + Class::forName("LibGreeter").isInstance(child)
            + " " + Class::forName("LibSquare").isInstance(widened));
    }

    // MYT-719: a class of this program that extends a library class. It had no
    // parent at run time (this program is registered before its libraries):
    // inherited fields were missing and getSuperclass() was null.
    public static function mainSubclassOfLib(): void {
        MainChild child = new MainChild();
        Class? sup = Class::forName("MainChild").getSuperclass();
        string supName = "none";
        if (sup != null) {
            supName = sup.getName();
        }
        MainCounter counter = new MainCounter(5);
        print("l: " + child.greet() + " / super " + supName + " / inherited " + counter.value());
    }
}
