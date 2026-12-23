#pragma once

#include "../../../ast/NodeClassesDeclaration.hpp"
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace environment { class Environment; }

namespace optimizer::passes::structural_equality
{
    // MYT-274: eligibility rules and inheritance walk for compiler-synthesized
    // hashCode() / equals(Object). Decides whether a class should receive
    // synthesized methods, and gathers the field set the synthesized bodies
    // should hash / compare (own + inherited instance fields).
    //
    // Skip rules (any one disqualifies):
    //   - Value classes (already covered by primitive-protocol JIT fast path)
    //   - Generic and abstract classes without @Data / @EqualsAndHashCode
    //   - Class with zero instance fields after walking parents
    //   - Class already declares the method (handled per-method, independently)
    //   - Parent declares hashCode or equals, child declares neither and adds
    //     no instance field -> the child inherits the parent's pair
    //   - Parent declares hashCode or equals but child does not declare BOTH
    //     -> hard error: InheritanceException
    //
    // A parent from a loaded library has no AST: the environment's definition of
    // it answers the same questions (MYT-726), so a subclass gets the same
    // equality whether its parent comes as source or as a .mtcLib.

    using ClassRegistry = std::unordered_map<std::string, ast::ClassNode*>;

    // The program's classes, and the definitions already loaded.
    struct ClassLookup
    {
        ClassRegistry program;
        std::shared_ptr<environment::Environment> environment;
    };

    class StructuralEqualityPolicy
    {
    public:
        // Whether the class has a parent other than Object that is known.
        static bool hasKnownParent(const ast::ClassNode* node, const ClassLookup& classes);

        // MYT-726: whether `node` would inherit both methods from an ancestor
        // whose pair is synthetic, so that they ignore `node`'s own fields.
        static bool inheritsSyntheticPair(const ast::ClassNode* node, const ClassLookup& classes);

        // True iff the class declares a USER-WRITTEN hashCode/0 (synthetic
        // methods are ignored). Used for parent-conflict detection: a parent
        // that this same pass synthesized doesn't count as "the parent has
        // its own contract", which would otherwise spuriously block the
        // child from being synthesized.
        static bool declaresHashCode(const ast::ClassNode* node);
        static bool declaresEquals(const ast::ClassNode* node);

        // True iff the class has ANY hashCode/equals method (including a
        // previously-synthesized one). Used for the "should we synthesize?"
        // gate so the pass is idempotent under fixed-point iteration of
        // OptimizationPassManager — a second invocation after methods are
        // already present must NOT add duplicates.
        static bool hasAnyHashCode(const ast::ClassNode* node);
        static bool hasAnyEquals(const ast::ClassNode* node);

        // True iff the class asks for equality: @Data or @EqualsAndHashCode.
        static bool requestsEquality(const ast::ClassNode* node);

        // Skip-by-class-shape: value, or abstract / generic without a request.
        static bool isShapeSkippable(const ast::ClassNode* node);

        // Returns the class's own declared instance (non-static) fields, in
        // declaration order. Inherited fields are NOT included — synthesis
        // composes via super.hashCode()/super.equals() instead, which avoids
        // private-field access issues across the inheritance boundary.
        static std::vector<const ast::FieldNode*> collectOwnInstanceFields(
            const ast::ClassNode* node);

        // True iff every own field has a type the synthesizer can safely emit
        // `.hashCode()` / `.equals()` calls or direct primitive arithmetic for.
        //
        // Two tiers, keyed on whether the class explicitly opted in via
        // @Data / @EqualsAndHashCode (`annotationRequested`):
        //   * NOT requested (automatic MYT-274 synthesis applied to every
        //     eligible class): int-primitive fields only. Anything else falls
        //     back to the slow Object native so value-equality semantics never
        //     change under a user who did not ask for them.
        //   * requested: the broadened set the pre-staged codegen handles —
        //     Int/Float/Bool/String primitives (all define equals/hashCode in
        //     lib/primitives) plus class/interface references (dispatch through
        //     Object, null-guarded). Parameterized generics (Array<T>,
        //     collection types) stay unsupported — no guaranteed value-equality
        //     contract — as do nullable non-object primitives.
        static bool allFieldsSafeForSynthesis(
            const std::vector<const ast::FieldNode*>& ownFields,
            bool annotationRequested);

        // True iff no ancestor up to Object holds state that equality over the
        // class's own fields would miss.
        static bool ancestorsHaveNoInstanceFields(
            const ast::ClassNode* node,
            const ClassLookup& classes);

        // True iff the immediate parent (if any) directly defines hashCode
        // (user-declared OR previously-synthesized). A parent without its own
        // (e.g. skipped from synthesis because of a string field) inherits one
        // that does not cover its fields, so the synthesis driver checks this
        // gate before emitting a super-compose path.
        static bool parentHasHashCodeMethod(
            const ast::ClassNode* node,
            const ClassLookup& classes);
        static bool parentHasEqualsMethod(
            const ast::ClassNode* node,
            const ClassLookup& classes);

        // True iff an ancestor declares hashCode or equals and the class adds
        // nothing they could miss: no instance field, neither method, no
        // equality annotation (`class IntList extends ArrayList<Int>`). It
        // inherits the pair, so there is nothing to synthesize or to reject.
        static bool inheritsDeclaredEquality(
            const ast::ClassNode* node,
            const ClassLookup& classes);

        // Throws InheritanceException if any ancestor declares hashCode or
        // equals while the immediate child does not declare BOTH. Walks up
        // to (excluding) the Object root.
        static void enforceParentConflictRule(
            const ast::ClassNode* node,
            const ClassLookup& classes);
    };
}
