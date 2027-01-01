// Run by C++ (LibraryTestSuite_EventLoop): a host that settles its own
// promises once a frame, as a game engine does.
import * from "../../lib/exceptions/Exception.mt";
class Script {
    public static string log = "";
    public static function async walk(string name): Promise<void> {
        for (int frame = 1; frame <= 3; frame = frame + 1) {
            await __native__myt681_nextFrame();
            Script::log = Script::log + name + frame + " ";
        }
    }
    public static function async fails(): Promise<void> {
        await __native__myt681_nextFrame();
        throw new Exception("lost in a frame");
    }
    public static function text(): string { return Script::log; }
}
