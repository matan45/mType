#pragma once
#include <string>
#include <vector>
#include <cstddef>

namespace vm::compiler::variables
{
    /**
     * Manages function call frames for proper local variable scoping
     * Tracks parameters, return types, and local variable slots per function
     */
    class FunctionFrameManager
    {
    public:
        struct FunctionFrame {
            size_t localStartSlot;
            int scopeDepthStart;
            std::string returnType;
            std::string uncheckedReturnType;  // For lambdas with the return type "auto": the type it stands for
            std::string functionName;  // Name of the function (for exception table access)
            bool isLambda = false;  // Track if this frame is for a lambda
            bool isAsync = false;   // Track if this frame is for an async function/lambda
            bool isConstructor = false;  // MYT-112: constructor frames implicitly return `this`
            size_t maxLocalSlot = 0;  // Track the maximum local slot used in this function
            std::vector<std::string> capturedVariableNames;  // For lambdas: names of captured outer variables (for shadowing check)
        };

        FunctionFrameManager() = default;
        ~FunctionFrameManager() = default;

        // Frame management
        void enterFunctionFrame(const std::string& functionName, const std::string& returnType, size_t localStartSlot,
                               int scopeDepthStart, bool isLambda = false, bool isAsync = false,
                               bool isConstructor = false);
        void exitFunctionFrame();

        // Frame information
        bool isInFunction() const;
        const FunctionFrame& currentFrame() const;
        FunctionFrame& currentFrame();

        // Return type checking
        std::string getReturnType() const;

        // Function name
        std::string getCurrentFunctionName() const;

        // Local count calculation
        size_t getLocalCount() const;

        // Update max local slot
        void updateMaxLocalSlot(size_t slot);

        // Check if in lambda
        bool isInLambda() const;

    private:
        std::vector<FunctionFrame> functionFrameStack;
    };
}
