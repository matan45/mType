#include "StringInterpolationTestSuite.hpp"

namespace tests::testSuite
{
    using namespace testFramework;

    void StringInterpolationTestSuite::setupTests()
    {
        // Pass tests
        addOutputVerificationTest("Basic Interpolation",
                                  passPath + "basicInterpolation.mt");
        addOutputVerificationTest("Expression Interpolation",
                                  passPath + "expressionInterpolation.mt");
        addOutputVerificationTest("Method Call Interpolation",
                                  passPath + "methodCallInterpolation.mt");
        addOutputVerificationTest("Multiple Interpolations",
                                  passPath + "multipleInterpolations.mt");
        addOutputVerificationTest("No Interpolation",
                                  passPath + "noInterpolation.mt");
        addOutputVerificationTest("Type Conversion",
                                  passPath + "typeConversion.mt");
        addOutputVerificationTest("Escaped Braces",
                                  passPath + "escapedBraces.mt");
        addOutputVerificationTest("Empty Segments",
                                  passPath + "emptySegments.mt");
        addOutputVerificationTest("Array Interpolation",
                                  passPath + "arrayInterpolation.mt");
        addOutputVerificationTest("Object Interpolation",
                                  passPath + "objectInterpolation.mt");
        addOutputVerificationTest("Whitespace Interpolation",
                                  passPath + "whitespaceInterpolation.mt");
        addOutputVerificationTest("Inner String Literal",
                                  passPath + "innerStringLiteral.mt");
        addOutputVerificationTest("STRING_BUILD Optimization",
                                  passPath + "stringBuildOptimization.mt");
        addOutputVerificationTest("Multi-Dimensional Array Interpolation",
                                  passPath + "multiDimArrayInterpolation.mt");

        // === CROSS-FEATURE EDGE CASES ===
        addOutputVerificationTest("Cast Inside Interpolation",
                                  passPath + "castInsideInterpolation.mt");
        addOutputVerificationTest("Interpolation Nested Quotes",
                                  passPath + "interpolationNestedQuotes.mt");
        addOutputVerificationTest("Interpolation Function Call",
                                  passPath + "interpolationFunctionCall.mt");
        addOutputVerificationTest("Interpolation Unicode",
                                  passPath + "interpolationUnicode.mt");

        // Error tests
        addTestFromFile("Empty Interpolation Error",
                        errorPath + "emptyInterpolation.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Unterminated Brace Error",
                        errorPath + "unterminatedBrace.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Unterminated String Error",
                        errorPath + "unterminatedString.mt",
                        TestType::ERROR_EXPECTED);

        // === MYT-612: concatenation and print call a declared toString() ===
        addOutputVerificationTest("MYT-612 Concatenation Calls toString",
                        passPath + "myt612ConcatCallsToString.mt");
        addOutputVerificationTest("MYT-612 A Throwing toString Reaches The Catch",
                        passPath + "myt612ConcatToStringThrows.mt");

        // === The parts are joined as text and may be null ===
        addOutputVerificationTest("Nullable Parts", passPath + "nullableParts.mt");
        addMtcRoundTripTest("Nullable Parts (.mtc)", passPath + "nullableParts.mt");
        addOutputVerificationTest("Adjacent Parts Are Not Added", passPath + "adjacentParts.mt");
        addMtcRoundTripTest("Adjacent Parts Are Not Added (.mtc)", passPath + "adjacentParts.mt");
        addTestFromFile("Nullable Operand Inside A Hole", errorPath + "nullableOperandInHole.mt",
                        TestType::ERROR_EXPECTED, "Cannot apply '+' to a nullable operand");

        // === An interpolated string in a hole of another ===
        addOutputVerificationTest("Nested Interpolation", passPath + "nestedInterpolation.mt");
        addTestFromFile("Nested Interpolation Not Closed", errorPath + "nestedUnterminated.mt",
                        TestType::ERROR_EXPECTED);
    }
}
