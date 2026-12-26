// MYT-556 (host test, ReflectionTestSuite_Discovery.cpp): discovery in a
// consumer of DiscoveryShapes, a .mtcLib whose sources were removed. args[0]
// is the installed library's path: the script unloads the library, checks
// that a Library kept from before is stale, and loads the library again.
import lib "DiscoveryShapes";
import * from "reflect/Class.mt";
import * from "primitives/String.mt";

@EntryPoint
class App {
    static function libraries(string when): void {
        Library[] loaded = Library::getLoaded();
        string text = "";
        for (Library library : loaded) {
            text = text + " " + library.getName();
        }
        print(when + ":" + text);
    }

    static function names(Class[] types): string {
        string text = "";
        for (Class type : types) {
            text = text + " " + type.getName();
        }
        return text;
    }

    static function inspect(Library library): void {
        print("classes:" + App::names(library.getClasses()));
        print("interfaces:" + App::names(library.getInterfaces()));
        print("with Shape:" + App::names(library.getClassesWithAnnotation("Shape")));
        print("program-wide Shape:" + App::names(Library::findClassesWithAnnotation("Shape")));
        Class circle = Class::forName("Circle");
        print("Circle: same Library=" + (circle.getLibrary() == library) + " file=" +
              circle.getSourceFile().endsWith("Shapes.mt"));
        print("Measured: file=" + Class::forName("Measured").getSourceFile().endsWith("Shapes.mt"));
    }

    public static function main(string[] args): void {
        App::libraries("loaded");
        Library[] loaded = Library::getLoaded();
        Library library = loaded[1];
        App::inspect(library);
        print("Class is the main program's: " + (Class::forName("Class").getLibrary() == loaded[0]));
        Library::unload("DiscoveryShapes");
        App::libraries("unloaded");
        print("Class still there: " + Class::forName("Class").getName());
        try {
            Class::forName("Circle");
        } catch (ClassNotFoundException e) {
            print("Circle gone: " + e.getMessage());
        }
        try {
            library.getClasses();
        } catch (IllegalStateException e) {
            print("kept Library: " + e.getMessage());
        }
        Library::load(args[0]);
        App::libraries("reloaded");
        Library again = Library::getLoaded()[1];
        print("new Library: " + (again != library) + " classes:" + App::names(again.getClasses()));
    }
}
