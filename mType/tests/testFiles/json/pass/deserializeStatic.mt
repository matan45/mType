// MYT-559: "__static" restores the static fields the class itself declares;
// a superclass's static field named there is not restored.

import * from "../../lib/json/Json.mt";

class Config {
    public static int retries = 3;
    public string name;
    public constructor(string name) { this.name = name; }
}

class Service extends Config {
    public static int level = 1;
    public constructor(string name) : super(name) { }
}

Service s = Json::deserializeAs("{\"name\": \"api\", \"__static\": {\"level\": 5, \"retries\": 9}}", "Service");
print(s.name);
print(Service::level);
print(Config::retries);
