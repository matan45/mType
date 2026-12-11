#pragma once

namespace tests::testFramework
{
    /**
     * Resets the process-wide state earlier tests left behind, before a
     * test builds its interpreter (TestCase::execute).
     *
     * The harness's own interpreters are gone by then (each test creates its
     * own and destroys it), so normally this is a full reset: the GC's
     * tracked objects, suspects, statistics and thresholds, and every
     * reflection handle.
     *
     * MYT-641: an interpreter that is still alive keeps what is its own.
     * That is one a callback test holds beyond its test, or a host that
     * embeds the framework; TestCase::execute used to build a second
     * interpreter itself and keep it for the whole test. The GC reset keeps a
     * live interpreter's tracked objects (GC::reset), and its reflection
     * handles stay valid: every interpreter's teardown releases its own
     * (MYT-629), the process-wide clear is only for what a dead one could
     * not name.
     */
    void resetProcessStateBetweenTests();
}
