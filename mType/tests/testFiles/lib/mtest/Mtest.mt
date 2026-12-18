// mtest — pure-mType unit-testing library (MYT-59).
//
// Canonical entry point: users import this single file.
//
//   import * from "<relative>/lib/mtest/Mtest.mt";
//
//   class MyTest extends TestSuite {
//       @Test
//       public function testSomething(): void {
//           assertEqual(1 + 1, 2);
//       }
//   }
//
//   TestRunner r = new TestRunner();
//   r.addClass("MyTest");   // or r.discover(): every class with a @Test method
//   await r.run();
//
// v1 known limitations (track in follow-ups):
//   * @Timeout is parsed but not enforced — no timing native yet.
//   * assertThrows matches by parsing the thrown exception's toString()
//     prefix (`ClassName: msg` convention used by lib/exceptions/).
//     Subclass matching is not supported; pass "Exception" for a
//     permissive any-exception match.
//   * Tests run sequentially (each awaited before the next); no parallel
//     test execution. Order follows reflection order, not source order.
//   * runAndExit() returns 0/1 but does NOT terminate — mType has no
//     exit() native. Output includes a FAILED/ALL-PASSED summary line.
//   * Suites are named with addClass(), or found with discover() (MYT-556):
//     every concrete class with a @Test method; run() runs only those added.
//   * @BeforeAll/@AfterAll must be static (as in JUnit); MYT-550 lets the
//     runner invoke them on a null receiver. A non-static one fails the
//     suite's tests with "must be static".

import * from "../annotations/Retention.mt";
import * from "../annotations/Targets.mt";
import * from "../collections/ArrayList.mt";
import * from "../exceptions/Exception.mt";
import * from "../primitives/String.mt";
import * from "../reflect/Class.mt";
import * from "../reflect/Method.mt";
import * from "../reflect/Annotation.mt";
import * from "../reflect/Constructor.mt";

import * from "./annotations/Test.mt";
import * from "./annotations/Lifecycle.mt";
import * from "./TestSuite.mt";
import * from "./ThrowingRunnable.mt";
import * from "./AssertionFailedException.mt";
import * from "./ExceptionName.mt";
import * from "./TestResult.mt";
import * from "./TestSuiteResult.mt";
import * from "./Assertions.mt";
import * from "./TestRunner.mt";
