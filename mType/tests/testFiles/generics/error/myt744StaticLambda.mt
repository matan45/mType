// MYT-744: nothing would bind the type parameter.
interface Op { function run(Object value): void; }
class Box<T> {
    public constructor() { }
    public static function run(): Op {
        return value -> { T kept = (T) value; };
    }
}
