// MYT-568: baseline for collecting a stream before the collection/stream
// refactor (MYT-573). TARGET: ~0.3-1s JIT-on.
// lib/stream has no collect()/Collectors API; toArray() is the only
// collecting terminal today (StreamImpl.toArray: fills a 16-slot T[] buffer,
// then copies into a trimmed T[size]). Path: ArrayList.stream() -> toArray()
// -> Int[]. No intermediate ops, so the cost is stream setup + toArray.
// The position-weighted checksum catches dropped or reordered elements.
//
// Inner sequence: M = 8 elements.
// Why 8 (MYT-254): docs/limitations.md recorded a depth-2 OSR inlining hang
// when a terminal loop and an inner iterator's advance() loop are both
// OSR-compiled (reported at ~6 or more elements). This pipeline has no
// iterator with its own loop (ListIterator has none), but M stays at 8, the
// size stream_pipeline_hot.mt is proven green at under JIT, so adding an
// intermediate op later stays on known-good ground. 8 < 16, so toArray's grow
// branch never runs. Scale N, not M.
// Checked on 2026-12-04 (MYT-568): M = 16 (and stream_pipeline_hot at
// M = 16) also completes with output identical to --no-jit, and MYT-254 is
// Done in Jira; M stays 8 so this stays comparable with stream_pipeline_hot.

import * from "../lib/collections/ArrayList.mt";
import * from "../lib/stream/Stream.mt";
import * from "../lib/primitives/Int.mt";

function collectChecksum(ArrayList<Int> xs): int {
    Int[] arr = xs.stream().toArray();
    int s = 0;
    for (int k = 0; k < arr.length; k = k + 1) {
        s = s + (k + 1) * arr[k].getValue();
    }
    return s;
}

int M = 8;
ArrayList<Int> data = new ArrayList<Int>();
for (int i = 0; i < M; i = i + 1) {
    data.add(new Int(i + 1));
}

int N = 25000;
int checksum = 0;
for (int j = 0; j < N; j = j + 1) {
    checksum = checksum + collectChecksum(data);
}

print("stream_collect_hot checksum=" + checksum);
