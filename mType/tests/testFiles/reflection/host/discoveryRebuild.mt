// MYT-556 (host test, ReflectionTestSuite_Discovery.cpp): what a program run
// in an interpreter that may have loaded DiscoveryBundle sees: the loaded
// libraries and Probe's library.
import * from "../../lib/reflect/Class.mt";

Library[] loaded = Library::getLoaded();
string text = "";
for (Library library : loaded) {
    text = text + " " + library.getName();
}
print("libraries:" + text);
try {
    Library? probeLibrary = Class::forName("Probe").getLibrary();
    if (probeLibrary != null) {
        print("Probe: " + probeLibrary.getName());
    }
} catch (ClassNotFoundException e) {
    print("Probe: not loaded");
}
