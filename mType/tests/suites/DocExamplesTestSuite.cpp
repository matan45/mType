#include "DocExamplesTestSuite.hpp"

namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        const std::string kFixtures = "mType/tests/testFiles/docExamples/";

        // The pages and, in the order they appear, the fixtures behind their samples.
        const std::vector<DocPage>& pages()
        {
            static const std::vector<DocPage> all = {
                { "website/docs/stdlib/reflect.md",
                  { "reflect/forNameKinds.mt", "reflect/getClassOfValues.mt", "reflect/assignability.mt",
                    "reflect/listMethods.mt", "reflect/lookupByTypes.mt", "reflect/memberTypes.mt",
                    "reflect/closedViews.mt", "reflect/modifiers.mt", "reflect/parameters.mt", "reflect/fieldGetSet.mt",
                    "reflect/staticFields.mt", "reflect/fieldSetTypeChecked.mt", "reflect/invokeMethods.mt",
                    "reflect/constructors.mt", "reflect/invocationTargetException.mt", "reflect/arrays.mt",
                    "reflect/readAnnotations.mt", "reflect/annotationClassValues.mt", "reflect/inheritedAnnotations.mt",
                    "reflect/annotationToObject.mt", "reflect/identity.mt", "reflect/errors.mt",
                    "reflect/discovery.mt", "reflect/proxies.mt" } },
                // The runtime section only (MYT-555): its samples are fixtures.
                { "website/docs/language/annotations.md",
                  { "annotations/retention.mt", "annotations/arrayParameters.mt" }, false },
                // MYT-701
                { "website/docs/language/async-await.md",
                  { "async/promisesAreValues.mt", "async/startsAtOnce.mt", "async/overlap.mt", "async/settledGoesOn.mt",
                    "async/jobOrder.mt", "async/sharedState.mt", "async/valueObjects.mt", "async/valueLambda.mt",
                    "async/rejection.mt", "async/twoRejections.mt", "async/programEnd.mt", "async/blockOn.mt",
                    "async/asyncMain.mt" } },
                // The other samples of this page need the internet.
                { "website/docs/stdlib/net.md", { "net/echo.mt" }, false },
            };
            return all;
        }
    }

    void DocExamplesTestSuite::setupTests()
    {
        for (const DocPage& page : pages())
        {
            // === MYT-555: each sample runs and prints what the page shows ===
            for (const std::string& fixture : page.fixtures)
            {
                addOutputVerificationTest("docs " + fixture, kFixtures + fixture);
            }
            // === MYT-555: the page shows exactly its fixtures ===
            addCallbackTest("docs " + page.markdown + " samples == fixtures", "",
                            [page](services::ScriptAPI&) { checkDocPage(page); });
        }
    }
}
