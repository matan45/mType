// MYT-598 fixture module: the other side of the diamond.
import * from "./Named.mt";

class RightThing implements Named {
    public function name(): string { return "right"; }
}
