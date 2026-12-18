// MYT-556 (host test, ReflectionTestSuite_Discovery.cpp): DiscoveryBundle
// bundles lib/reflect; this program registered Class, Method and the rest
// first, so they are not the library's. Unloading the library removes Probe
// and leaves them (it used to remove every name the library exported).
import * from "../../lib/reflect/Class.mt";

Library::load("mType/tests/testFiles/reflection/discovery/bundle/libs/DiscoveryBundle.mtcLib");
Library[] loaded = Library::getLoaded();
print("loaded: " + loaded[loaded.length - 1].getName() + " classes=" + loaded[loaded.length - 1].getClasses().length);
Library::unload("DiscoveryBundle");
print("Class: " + Class::forName("Class").getName() + ", Method: " + Class::forName("Method").getName());
try {
    Class::forName("Probe");
} catch (ClassNotFoundException e) {
    print("Probe: " + e.getMessage());
}
print("libraries: " + Library::getLoaded().length);
