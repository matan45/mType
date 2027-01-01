#pragma once

// MYT-681: what the async fixtures written before the change wait for. The
// story that reaches a target sets its flag; the file goes with the last one.
namespace tests::testSuite::asyncCanaries
{
    // A pending await detaches its own function only; what waited goes on in
    // the order in which it began to wait. Needs the async main of MYT-699.
    inline constexpr bool kDetach = true;      // MYT-689, MYT-693
    // Compiled code does the same: it hands its frame over at the await.
    inline constexpr bool kCompiled = true;    // MYT-694
    // The program lives as long as it has work, without a cap.
    inline constexpr bool kLifetime = true;    // MYT-696
    // A wait that nothing can end is an error with its place.
    inline constexpr bool kHonestEnd = true;   // MYT-683, MYT-696
    // A rejection nobody handled is reported and ends the program.
    inline constexpr bool kUnhandled = true;   // MYT-698
}
