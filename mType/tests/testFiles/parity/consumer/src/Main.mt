// MYT-592: the parity workloads called from a consumer exe; their code (and
// the standard library they use) comes precompiled from ParityLib.mtcLib.
import lib "ParityLib";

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
