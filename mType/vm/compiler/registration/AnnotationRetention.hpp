#pragma once
#include <cstddef>
#include <memory>
#include <vector>
#include "../../../ast/nodes/annotations/AnnotationNode.hpp"
#include "../../../environment/Environment.hpp"
#include "../../bytecode/BytecodeProgram.hpp"

namespace vm::compiler::registration
{
    // MYT-110: populate AnnotationData from an AST AnnotationNode (typed args).
    // Single source of truth for ClassRegistrar and FunctionRegistrar.
    void populateAnnotationData(
        bytecode::BytecodeProgram::AnnotationData& out,
        const ast::nodes::annotations::AnnotationNode& node);

    // MYT-109 + MYT-110: returns true if the annotation should be retained at
    // runtime and in bytecode. SOURCE-retention annotations are dropped before
    // class/function registration so they are invisible to reflection and are
    // not serialized into the .mtc file.
    //
    // `@Retention(SOURCE)` may land in the AnnotationNode under either:
    //   * "policy" — explicit named arg `@Retention(policy = SOURCE)`
    //   * "__positional__" — positional shorthand `@Retention(SOURCE)`
    bool shouldRetainAnnotation(
        const ast::nodes::annotations::AnnotationNode& annotation,
        const std::shared_ptr<environment::Environment>& environment);

    using AnnotationNodeList = std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>;

    // MYT-108 / MYT-109: the serialized form of the retained annotations
    // (SOURCE retention stripped). Shared by class, member and (MYT-651)
    // interface-method metadata.
    std::vector<bytecode::BytecodeProgram::AnnotationData> retainedAnnotationData(
        const AnnotationNodeList& nodes,
        const std::shared_ptr<environment::Environment>& environment);

    // MYT-110: the same per parameter, one list per parameter (padded with
    // empty lists up to parameterCount).
    std::vector<std::vector<bytecode::BytecodeProgram::AnnotationData>> retainedParameterAnnotationData(
        const std::vector<AnnotationNodeList>& perParameter, size_t parameterCount,
        const std::shared_ptr<environment::Environment>& environment);
}
