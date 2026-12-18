import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Config {
    public static int retries = 3;
    public static final int MAX = 10;
}

Field retries = Class::forName("Config").getField("retries");
retries.set(null, new Int(5));                     // a static field: null receiver
print(retries.get(null) + " " + Config::retries);  // 5 5
Field max = Class::forName("Config").getField("MAX");
max.setAccessible(true);
try {
    max.set(null, new Int(11));
} catch (IllegalAccessException e) {
    print(e.getMessage());   // Cannot modify static final field Config.MAX
}
