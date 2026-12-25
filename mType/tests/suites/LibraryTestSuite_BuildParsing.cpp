#include "LibraryTestSuite.hpp"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../../project/ProjectBuilder.hpp"
#include "../../project/ProjectConfig.hpp"
#include "../../services/BytecodeService.hpp"
#include "../../services/ScriptInterpreter.hpp"

// MYT-742: a build parses a file once for all the files that import it. The
// passes of one compilation must not show in the next one.
namespace tests::testSuite
{
    using namespace testFramework;
    namespace fs = std::filesystem;

    namespace
    {
        // Shared.mt has what passes write into a tree: generated methods, the
        // import that getClass() brings, constants, a lambda, a virtual call.
        const std::map<std::string, std::string> kSources{
            {"Shared.mt", R"(
@Data public class Row { private int id = 2 * 3 + 1; private string name = "a" + "b"; }
@ToString public class Named { private string name = "n"; }
public class Shared {
    public static function describe(Row row): string { return row.getClass().getName() + row.toString(); }
    public static function twice(int n): int { if (false) { return 0; } return n * 2; }
}
)"},
            {"Broken.mt", "class Broken {\n    public function f(: int { return 1; }\n}\n"},
            {"A.mt", "import * from \"./Shared.mt\";\nprint(Shared::describe(new Row()));\n"},
            {"B.mt", "import * from \"./A.mt\";\nimport * from \"./Shared.mt\";\nprint(Shared::twice(4));\n"},
            {"C.mt", "import { Named } from \"./Shared.mt\";\nprint(new Named().toString());\n"},
            {"UsesBroken.mt", "import * from \"./Broken.mt\";\nprint(1);\n"},
        };

        std::string contentOf(const fs::path& path)
        {
            std::ifstream file(path, std::ios::binary);
            if (!file) throw std::runtime_error("not written: " + path.string());
            return {std::istreambuf_iterator<char>(file), {}};
        }

        project::ProjectConfig writeProject(const fs::path& root)
        {
            project::ProjectConfig config;
            config.name = "Shared";
            config.projectRoot = root.string();
            config.source.include = {"*.mt"};
            config.imports.searchPaths = {fs::absolute("mType/tests/testFiles").string()};
            fs::remove_all(root);
            fs::create_directories(root / "alone");
            for (const auto& [name, text] : kSources)
            {
                std::ofstream(root / name) << text;
                config.resolvedSourceFiles.push_back((root / name).string());
            }
            return config;
        }

        void buildMatchesSingleCompilations(services::ScriptAPI&)
        {
            RemoveOnExit cleanup;
            const fs::path root = fs::temp_directory_path() / "mtype_build_parsing";
            cleanup.paths.push_back(root);
            const project::ProjectConfig config = writeProject(root);

            const auto result = project::ProjectBuilder().build(config);
            if (result.filesCompiled != 4 || result.filesFailed != 2)
                throw std::runtime_error("expected Broken.mt and UsesBroken.mt to fail, and nothing else");

            for (const std::string name : {"Shared", "A", "B", "C"})
            {
                const fs::path alone = root / "alone" / (name + ".mtc");
                services::ImportConfig imports;
                imports.searchPaths = config.imports.searchPaths;
                services::ScriptInterpreter().compileToFile((root / (name + ".mt")).string(), alone.string(), imports);
                if (contentOf(alone) != contentOf(root / "build" / (name + ".mtc")))
                    throw std::runtime_error(name + ".mtc of the build differs from " + name + ".mt compiled alone");
            }
        }
    }

    void LibraryTestSuite::setupBuildParsingTests()
    {
        addCallbackTest("MYT-742 A Build Compiles Each File As If Alone", "", buildMatchesSingleCompilations);
    }
}
