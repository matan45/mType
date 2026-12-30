#pragma once
#include <string>

namespace project
{
    /**
     * What a project, a package and a library may be called (MYT-757). The
     * name is a file name (<name>.exe, <name>.mtcLib) and a package's folder,
     * on every system: a library built on Linux is used on Windows.
     *
     * A name is one file name, or `@scope/name`, a folder and a file name.
     */
    class ProjectNames
    {
    public:
        // Why it cannot be a name, to follow the name in an error message;
        // empty when it can.
        static std::string problemWithName(const std::string& name);

        // The version of a project is the name of a folder in the registry.
        // It may be empty.
        static std::string problemWithVersion(const std::string& version);

        // The versions a <Package> asks for: a range of them, or a version of
        // any form that a file name can have.
        static std::string problemWithVersionRange(const std::string& range);
    };
}
