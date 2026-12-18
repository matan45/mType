// MYT-539: annotation-driven discovery, the scan lib/mtest/TestRunner.mt does
// for every suite. MYT-556: each round first finds the suites by their
// class-level @Suite (Library::findClassesWithAnnotation, a registry scan)
// instead of naming them. Medians are recorded in docs/bench-baseline.md.
// TARGET: ~1-5s JIT-on and --no-jit.
// Path: Library::findClassesWithAnnotation, getDeclaredMethods (one Method
// wrapper per method), Method.hasAnnotation / getAnnotation and
// Annotation.getString / getInt.
// collectAnnotated copies TestRunner._collect; the per-test lookups copy
// TestRunner._runOneTest (Disabled reason, Test expected, Timeout millis).

import * from "../lib/reflect/Class.mt";
import * from "../lib/reflect/Method.mt";
import * from "../lib/reflect/Annotation.mt";
import * from "../lib/mtest/annotations/Test.mt";
import * from "../lib/mtest/annotations/Lifecycle.mt";

annotation Suite {
}

@Suite
class SuiteA {
    @BeforeEach
    public function setUp(): void { }

    @AfterEach
    public function tearDown(): void { }

    @Test
    public function addsNumbers(): void { }

    @Test
    public function subtractsNumbers(): void { }

    @Test(expected = "IllegalStateException")
    public function rejectsBadState(): void { }

    public function helper(): void { }
}

@Suite
class SuiteB {
    @BeforeAll
    public static function init(): void { }

    @Test
    public function parsesInput(): void { }

    @Test
    @Timeout(millis = 50)
    public function parsesQuickly(): void { }

    @Test
    @Disabled(reason = "flaky on CI")
    public function parsesHugeInput(): void { }

    public function helper(): void { }
}

@Suite
class SuiteC {
    @BeforeEach
    public function reset(): void { }

    @Test
    public function first(): void { }

    @Test
    public function second(): void { }

    @Test
    @Timeout(millis = 200)
    public function third(): void { }

    @Test
    public function fourth(): void { }

    @AfterAll
    public static function done(): void { }
}

@Suite
class SuiteD {
    @Test
    public function opens(): void { }

    @Test(expected = "RuntimeException")
    public function failsToOpen(): void { }

    @Test
    @Disabled(reason = "not ready")
    public function reopens(): void { }

    @AfterEach
    public function close(): void { }

    public function helperOne(): void { }

    public function helperTwo(): void { }
}

@Suite
class SuiteE {
    @BeforeAll
    public static function startServer(): void { }

    @AfterAll
    public static function stopServer(): void { }

    @BeforeEach
    public function connect(): void { }

    @AfterEach
    public function disconnect(): void { }

    @Test
    public function sends(): void { }

    @Test
    @Timeout(millis = 1000)
    public function receives(): void { }

    @Test
    public function retries(): void { }
}

@Suite
class SuiteF {
    @Test
    public function alpha(): void { }

    @Test
    public function beta(): void { }

    public function helper(): void { }
}

function collectAnnotated(Method[] methods, string annName): Method[] {
    int count = 0;
    for (int i = 0; i < methods.length; i = i + 1) {
        if (methods[i].hasAnnotation(annName)) {
            count = count + 1;
        }
    }
    Method[] out = new Method[count];
    int w = 0;
    for (int i = 0; i < methods.length; i = i + 1) {
        if (methods[i].hasAnnotation(annName)) {
            out[w] = methods[i];
            w = w + 1;
        }
    }
    return out;
}

int ROUNDS = 3750;
int methodCount = 0;
int testCount = 0;
int hookCount = 0;
int disabledCount = 0;
int timeoutMillis = 0;
int strLen = 0;
int suiteCount = 0;

for (int round = 0; round < ROUNDS; round = round + 1) {
    Class[] suites = Library::findClassesWithAnnotation("Suite");
    suiteCount = suiteCount + suites.length;
    for (int k = 0; k < suites.length; k = k + 1) {
        Class cls = suites[k];
        Method[] methods = cls.getDeclaredMethods();
        methodCount = methodCount + methods.length;

        Method[] beforeAll = collectAnnotated(methods, "BeforeAll");
        Method[] afterAll = collectAnnotated(methods, "AfterAll");
        Method[] beforeEach = collectAnnotated(methods, "BeforeEach");
        Method[] afterEach = collectAnnotated(methods, "AfterEach");
        Method[] tests = collectAnnotated(methods, "Test");
        hookCount = hookCount + beforeAll.length + afterAll.length + beforeEach.length + afterEach.length;
        testCount = testCount + tests.length;

        for (int t = 0; t < tests.length; t = t + 1) {
            Method test = tests[t];
            if (test.hasAnnotation("Disabled")) {
                disabledCount = disabledCount + 1;
                Annotation? disabled = test.getAnnotation("Disabled");
                if (disabled != null) {
                    strLen = strLen + strLength(disabled.getString("reason"));
                }
            } else {
                Annotation? testAnn = test.getAnnotation("Test");
                if (testAnn != null) {
                    strLen = strLen + strLength(testAnn.getString("expected"));
                }
                if (test.hasAnnotation("Timeout")) {
                    Annotation? timeout = test.getAnnotation("Timeout");
                    if (timeout != null) {
                        timeoutMillis = timeoutMillis + timeout.getInt("millis");
                    }
                }
            }
        }
    }
}

print("reflection_discovery_scan rounds=" + ROUNDS + " suites=" + suiteCount + " methods=" + methodCount + " tests=" + testCount +
      " hooks=" + hookCount + " disabled=" + disabledCount + " timeoutMillis=" + timeoutMillis +
      " strLen=" + strLen);
