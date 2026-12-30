// MYT-549: first of two builds (myt549TargetSecond.mt). A host resolves
// Target.answer to a call target, the interpreter is rebuilt, and the kept
// target must be rejected as stale. Imports nothing, so MYT-547's test also
// uses it for getClass without lib/reflect.
class Target {
    public constructor() {
    }

    public function answer(): string {
        return "first build";
    }
}
