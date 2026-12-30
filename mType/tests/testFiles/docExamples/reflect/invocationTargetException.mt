import * from "../../lib/reflect/Class.mt";

class Worker {
    public function run(): void {
        throw new IllegalStateException("bad state");
    }
}

Method run = Class::forName("Worker").getMethod("run", 0);
try {
    run.invoke(new Worker(), new Object[0]);
} catch (InvocationTargetException e) {
    print(e.getMessage());           // IllegalStateException: bad state
    Exception? cause = e.getCause();
    if (cause != null) {
        print(cause.getMessage());   // bad state
    }
}
