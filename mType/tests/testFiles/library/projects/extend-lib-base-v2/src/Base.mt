// MYT-719: a later ExtendBase (../extend-lib-base) without BaseNode.x, loaded
// by a consumer compiled against the earlier one.
class BaseNode {
    public constructor() { }

    public function id(): string {
        return "A";
    }
}
