// MYT-568: baseline for Stream.distinct() before the collection/stream
// refactor (MYT-573). TARGET: ~0.3-1s JIT-on.
// Path: ArrayList.stream() -> StreamImpl.distinct() -> DistinctIterator
// (linear scan of a T[16] `seen` buffer; `==` on Int value objects compares
// by value in both tiers) -> count(). No lambdas, so the delta against
// stream_pipeline_hot.mt is distinct() itself.
//
// Inner sequence: M = 8 elements (D = 4 distinct values, each stored twice).
// Why 8 (MYT-254): docs/limitations.md recorded a depth-2 OSR inlining hang
// when a count()-style terminal loop and an inner iterator's advance() loop
// are both OSR-compiled (reported at ~6 or more elements).
// DistinctIterator.advance() has the same hasNextElement shape as
// FilteringIterator.advance(); 8 is the size stream_pipeline_hot.mt is proven
// green at under JIT. Scale N, not M. D = 4 < 16 keeps `seen` from growing.
// Checked on 2026-12-04 (MYT-568): M = 16 (and stream_pipeline_hot at
// M = 16) also completes with output identical to --no-jit, and MYT-254 is
// Done in Jira; M stays 8 so this stays comparable with stream_pipeline_hot.

import * from "../lib/collections/ArrayList.mt";
import * from "../lib/stream/Stream.mt";
import * from "../lib/primitives/Int.mt";

function countDistinct(ArrayList<Int> xs): int {
    return xs.stream().distinct().count();
}

int D = 4;
ArrayList<Int> data = new ArrayList<Int>();
for (int i = 0; i < D; i = i + 1) {
    data.add(new Int(i + 1));
    data.add(new Int(i + 1));
}

int N = 5000;
int total = 0;
for (int j = 0; j < N; j = j + 1) {
    total = total + countDistinct(data);
}

// One value-level check after the hot loop (runs on the warm path).
Int[] uniq = data.stream().distinct().toArray();
int sum = 0;
for (int k = 0; k < uniq.length; k = k + 1) {
    sum = sum + uniq[k].getValue();
}

print("stream_distinct_hot total=" + total + " uniq=" + uniq.length + " sum=" + sum);
