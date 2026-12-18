import * from "../../lib/reflect/Class.mt";

class Home { }

annotation Route {
    string path;
    int weight = 5;
    Class handler;
}

@Route(path = "/home", handler = Home)
class Page { }

Annotation? route = Class::forName("Page").getAnnotation("Route");
if (route != null) {
    Object o = route.toObject();
    Class type = o.getClass();
    print(type.getName());                                          // Route
    print(type.getField("path").get(o));                            // /home
    print(type.getField("weight").get(o));                          // 5: the default
    print(type.getField("handler").get(o) == Class::forName("Home"));  // true: a Class
    print(route.toObject() == o);                                   // true: one object
}
