#pragma once
#include "../testFramework/TestSuite.hpp"

namespace tests::testSuite
{
    /**
     * Test suite for .mtcLib library linking features (MYT-76 through MYT-94).
     * Tests library build, compile-time linking, runtime loading,
     * and all language features across library boundaries.
     */
    class LibraryTestSuite : public testFramework::TestSuite
    {
    private:
        inline static const std::string basePath = "mType/tests/testFiles/library/";
        inline static const std::string passPath = "mType/tests/testFiles/library/pass/";
        inline static const std::string errorPath = "mType/tests/testFiles/library/error/";
        inline static const std::string libsPath = "mType/tests/testFiles/library/libs/";

    public:
        explicit LibraryTestSuite() : TestSuite("Library Linking Test Suite") {}
        void setupTests() override;

    private:
        // Unit tests for foundation components
        void setupSerializationTests();
        void setupFormatV16Tests();  // MYT-611 (LibraryTestSuite_FormatV16.cpp)
        void setupFormatV19Tests();  // MYT-545 (LibraryTestSuite_FormatV19.cpp)
        void setupFormatV20Tests();  // MYT-651 (LibraryTestSuite_FormatV20.cpp)
        void setupDamagedFileTests();  // MYT-739 (LibraryTestSuite_DamagedFiles.cpp)
        void setupMainExtendsLibTests();  // MYT-719 (LibraryTestSuite_MainExtendsLib.cpp)
        void setupWaitTests();            // LibraryTestSuite_Waits.cpp
        void setupBlockOnTests();  // MYT-699 (LibraryTestSuite_BlockOn.cpp)
        void setupGenericArgumentTests();  // MYT-732 (LibraryTestSuite_GenericArguments.cpp)
        void setupFunctionCallTests();  // MYT-744 (LibraryTestSuite_FunctionCalls.cpp)
        void setupNullableParameterTests();  // MYT-750 (LibraryTestSuite_NullableParameters.cpp)
        void setupOverloadBoundTests();  // MYT-750 (LibraryTestSuite_OverloadBounds.cpp)
        void setupSharedProgramTests();  // MYT-719 (LibraryTestSuite_SharedPrograms.cpp)
        void setupCachedSiteTests();  // MYT-745 (LibraryTestSuite_CachedSites.cpp)
        void setupFieldAccessTests();  // MYT-745 (LibraryTestSuite_FieldAccess.cpp)
        void setupNullElementTests();  // MYT-749 (LibraryTestSuite_NullElements.cpp)
        void setupOpenValueTests();    // MYT-752 (LibraryTestSuite_OpenValues.cpp)
        void setupDiamondTests();      // MYT-752 (LibraryTestSuite_Diamonds.cpp)
        void setupOldObjectTests();    // MYT-745 (LibraryTestSuite_OldObjects.cpp)
        void setupStaticFieldTests();  // MYT-738 (LibraryTestSuite_StaticFields.cpp)
        void setupAsyncUnloadTests();  // MYT-719 (LibraryTestSuite_AsyncUnload.cpp)
        void setupLoadInitializerTests();  // LibraryTestSuite_LoadInitializers.cpp
        void setupKindClashTests();  // MYT-718 (LibraryTestSuite_KindClash.cpp)
        void setupOverlapTests();  // MYT-686 (LibraryTestSuite_Overlap.cpp)
        void setupSameNameTests();  // MYT-718 (LibraryTestSuite_SameName.cpp)
        void setupSameNameClashTests();
        void setupSameNameLibrariesTests();  // LibraryTestSuite_SameNameLibraries.cpp
        void setupOtherCodeTests();  // MYT-737 (LibraryTestSuite_OtherCode.cpp)
        void setupRebuildTests();    // MYT-737 (LibraryTestSuite_Rebuild.cpp)
        void setupProcessStateTests();  // MYT-613 (LibraryTestSuite_ProcessState.cpp)
        void setupWorkerThreadTests();  // MYT-640 (LibraryTestSuite_WorkerThreads.cpp)
        void setupEventLoopTests();  // MYT-681 (LibraryTestSuite_EventLoop.cpp)
        void setupNetErrorTests();  // MYT-644 (LibraryTestSuite_NetErrors.cpp)
        void setupLargeDeclarationTests();  // MYT-742 (LibraryTestSuite_LargeDeclarations.cpp)
        void setupBuildParsingTests();  // MYT-742 (LibraryTestSuite_BuildParsing.cpp)
        void setupPackageTests();  // MYT-757 (LibraryTestSuite_Packages.cpp)
        void setupPackageVersionTests();  // MYT-757 (LibraryTestSuite_PackageVersions.cpp)
        void setupProjectRunTests();  // MYT-757 (LibraryTestSuite_ProjectRuns.cpp)
        void setupSameCodeTests();  // MYT-757 (LibraryTestSuite_SameCode.cpp)
        void setupTypeSignatureTests();
        void setupDependencyResolverTests();
        void setupMtcLibBuilderTests();

        // Integration tests for library build + load pipeline
        void setupBuildTests();
        void setupLinkingTests();
        void setupRuntimeLoadingTests();

        // MYT-100: Transitive dependency loading tests
        void setupTransitiveDependencyTests();

        // MYT-101: Native loadLibrary/unloadLibrary API tests
        void setupNativeLoadLibraryTests();
        void setupUnloadLibraryTests();

        // Feature tests across library boundaries
        void setupClassTests();
        void setupInterfaceTests();
        void setupGenericsTests();
        void setupArrayTests();
        void setupLambdaTests();
        void setupAsyncTests();
        void setupCastTests();
        void setupImportTests();
        void setupCollectionTests();
        void setupReflectionTests();
        void setupValueClassTests();
        void setupForEachTests();
        void setupTryCatchTests();
        void setupStaticTests();
        void setupInheritanceTests();
        void setupModifierTests();
        void setupStreamTests();
        void setupPatternMatchingTests();
    };
}
