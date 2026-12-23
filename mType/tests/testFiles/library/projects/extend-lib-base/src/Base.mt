// MYT-719: the library ExtendLib depends on (../extend-lib).
class BaseNode {
    public int x = 1;

    public constructor() { }

    public function id(): string {
        return "A" + this.x;
    }
}
