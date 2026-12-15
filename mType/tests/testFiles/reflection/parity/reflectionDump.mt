// MYT-548: the reflection parity dump of the corpus, from source. The suite
// also runs this file through a .mtc, and the same dumper from a consumer of
// the corpus built as a .mtcLib (consumer/), and compares the outputs.
import * from "corpus/src/ReflectionCorpus.mt";
import * from "ReflectionDumper.mt";

ReflectionDumper::run();
