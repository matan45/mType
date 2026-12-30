// MYT-548: the reflection parity dump of the corpus loaded from a .mtcLib
// whose sources were removed (the suite builds ../corpus into a temporary
// copy, installs the library in libs/ and deletes the copy). Same dumper as
// the source and .mtc runs (../ReflectionDumper.mt); the corpus types are
// named only as strings, never as types of this program (MYT-648).
import lib "ReflectionCorpus";
import * from "../../ReflectionDumper.mt";

@EntryPoint
class App {
    public static function main(string[] args): void {
        ReflectionDumper::run();
    }
}
