// Test: Invoking a private method without setAccessible(true) should throw error

import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";

class Secret {
    private function hidden(): int {
        return 42;
    }
}

Class secretClass = Class::forName("Secret");
Method hiddenMethod = secretClass.getDeclaredMethod("hidden", 0);

Secret obj = new Secret();
Object[] emptyArgs = new Object[0];

// accessible is false by default: IllegalAccessException
Object result = hiddenMethod.invoke(obj, emptyArgs);

print("Should not reach here");
