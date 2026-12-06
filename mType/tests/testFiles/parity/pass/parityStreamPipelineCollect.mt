// MYT-592: the streamPipelineCollect parity workload from source (and, registered as
// MTC_ROUNDTRIP, from .mtc). The .mtcLib and exe forms run the same code:
// see parity/lib/src/Parity.mt.
import * from "../lib/src/Parity.mt";

Parity::streamPipelineCollect();
