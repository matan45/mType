// MYT-598 fixture module: one side of the diamond.
import * from "./Named.mt";

class LeftThing implements Named {
    public function name(): string { return "left"; }
}
