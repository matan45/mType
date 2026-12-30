import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/String.mt";

annotation Plugin {
}

@Plugin
class Exporter { }

@Plugin
class Importer { }

class Helper { }

Library main = Library::getLoaded()[0];
print(main.getName() + " " + main.isMainProgram());     // <main> true
Class[] plugins = Library::findClassesWithAnnotation("Plugin");
for (Class plugin : plugins) {
    print(plugin.getName());                             // Exporter, then Importer
}
Class helper = Class::forName("Helper");
print(helper.getLibrary() == main);                      // true
print(helper.getSourceFile().endsWith("discovery.mt"));  // true: where it is declared
