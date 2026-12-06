// MYT-592: the parity workloads compiled from source into a standalone exe.
import * from "../../lib/src/Parity.mt";

@EntryPoint
class App {
    public static function main(string[] args): void {
        Parity::collectionsCore();
        Parity::hashMapNativeAndUserKey();
        Parity::streamPipelineCollect();
        Parity::nullableTerminals();
        Parity::lambdaCapture();
    }
}
