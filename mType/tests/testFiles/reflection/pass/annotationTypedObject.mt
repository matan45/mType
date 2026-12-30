// MYT-554: Annotation.toObject() returns the annotation as an object whose
// public final fields are its parameters, with default values filled in and
// Class values as Class; the same object on every call.
import * from "../../lib/reflect/Class.mt";

class Home { }

annotation Route {
    string path;
    int weight = 5;
    bool secure = false;
    Class handler;
    string? note = null;
}

@Route(path = "/home", handler = Home)
class Page { }

Annotation? route = Class::forName("Page").getAnnotation("Route");
if (route != null) {
    Object o = route.toObject();
    Class oc = o.getClass();
    print("class: " + oc.getName());
    print("path: " + oc.getField("path").get(o));
    print("weight (default): " + oc.getField("weight").get(o));
    print("secure (default): " + oc.getField("secure").get(o));
    Class handler = (Class) oc.getField("handler").get(o);
    print("handler is Home: " + (handler == Class::forName("Home")));
    print("note is null: " + (oc.getField("note").get(o) == null));
    print("handler field type: " + oc.getField("handler").getTypeName());
    print("weight field final: " + oc.getField("weight").isFinal());
    print("same object: " + (route.toObject() == o));
}

// Expected output:
// class: Route
// path: /home
// weight (default): 5
// secure (default): false
// handler is Home: true
// note is null: true
// handler field type: Class
// weight field final: true
// same object: true
