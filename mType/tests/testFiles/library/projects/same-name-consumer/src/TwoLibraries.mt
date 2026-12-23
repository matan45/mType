// MYT-718: the two libraries have different classes named Counter.
import lib "SameNameLib";
import lib "SameNameOtherLib";

class App {
    public static function main(): void { print(OtherUser::use() + LibUser::counter()); }
}
