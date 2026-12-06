// MYT-629: bootstrap of "MYT-629 an instance-pool bucket dies with its class"
// (LibraryTestSuite_ProcessState.cpp). Declarations only. makeSome() creates
// and drops instances of Thing, so the process-wide ObjectInstancePool gets a
// bucket for this interpreter's Thing class.
class Thing {
    public int v;
    public constructor(int v) { this.v = v; }
}

function makeSome(): int {
    int sum = 0;
    for (int i = 0; i < 50; i = i + 1) {
        Thing t = new Thing(i);
        sum = sum + t.v;
    }
    return sum;
}
