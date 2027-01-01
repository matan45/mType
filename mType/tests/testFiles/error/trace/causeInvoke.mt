// MYT-698 follow-up: what a method called by reflection threw is the cause of
// the InvocationTargetException, and has one of its own here.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/RuntimeException.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";

class Job {
    public constructor() {}
    public function run(): void {
        throw new RuntimeException("job failed", new Exception("no input"));
    }
}

Method run = Class::forName("Job").getMethod("run", 0);
run.invoke(new Job(), new Object[0]);
