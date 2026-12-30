#pragma once
#include "../../value/ValueType.hpp"
#include "../../ast/AccessModifier.hpp"
#include "../../ast/nodes/annotations/AnnotationNode.hpp"
#include "../../types/UnifiedType.hpp"
#include <memory>
#include <string>
#include <vector>

namespace runtimeTypes::klass
{
    using namespace value;

    // MYT-604: whether a field was declared `?`. Fields registered from
    // source know it, and so do fields loaded from .mtc / .mtcLib metadata
    // since format v16 (MYT-611). A field built any other way stays Unknown
    // and is treated as nullable.
    enum class FieldNullability : uint8_t
    {
        Unknown,
        Nullable,
        NonNull
    };

    class FieldDefinition
    {
    private:
        std::string name;
        ValueType type;
        Value value;
        bool isStaticField;
        bool isFinalField;
        bool isInitializedField; // Track if final field has been initialized
        ast::AccessModifier accessModifier;
        // MYT-604. One byte after the uint8_t access modifier: it sits in the
        // padding before unifiedType, so the layout is unchanged.
        FieldNullability declaredNullability = FieldNullability::Unknown;

        // Type information for precise type handling (UnifiedType)
        ::types::UnifiedTypePtr unifiedType;

        // MYT-108: per-field annotations populated by ClassRegistrar.
        std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>> annotations;

        // MYT-545: the name of the class that declares the field (set once by
        // ClassDefinition::addInstanceField / addStaticField).
        std::string declaringClassName;

    public:
        const std::string& getName() const { return name; }

        const std::string& getDeclaringClassName() const { return declaringClassName; }
        void setDeclaringClassName(std::string className) { declaringClassName = std::move(className); }

        // Legacy constructor for backward compatibility
        explicit FieldDefinition(const std::string& n, ValueType t, const Value& v = {},
                        bool stat = false, bool fin = false,
                        ast::AccessModifier modifier = ast::AccessModifier::PRIVATE)
            : name(n), type(t), value(v),
              isStaticField(stat), isFinalField(fin), isInitializedField(false), accessModifier(modifier),
              unifiedType(nullptr)
        {
        }

        // Constructor with unified type information
        explicit FieldDefinition(const std::string& n, ValueType t,
                        ::types::UnifiedTypePtr uType,
                        const Value& v = {},
                        bool stat = false, bool fin = false,
                        ast::AccessModifier modifier = ast::AccessModifier::PRIVATE)
            : name(n), type(t), value(v),
              isStaticField(stat), isFinalField(fin), isInitializedField(false), accessModifier(modifier),
              unifiedType(std::move(uType))
        {
        }

        const ValueType& getType() const { return type; }
        void setType(const ValueType& t) { type = t; }

        const Value& getValue() const { return value; }
        void setValue(const Value& v) {
            value = v;
            if (isFinalField) {
                isInitializedField = true; // Mark as initialized when setting a final field
            }
        }

        // What a new object holds in this field: the declared value, else the
        // default of the type (0, 0.0, false, "", null).
        Value getInitialValue() const;

        FieldNullability getDeclaredNullability() const { return declaredNullability; }
        void setDeclaredNullability(FieldNullability nullability) { declaredNullability = nullability; }

        bool isStatic() const { return isStaticField; }
        void setStatic(bool stat) { isStaticField = stat; }

        bool isFinal() const { return isFinalField; }
        void setFinal(bool fin) { isFinalField = fin; }

        bool isInitialized() const { return isInitializedField; }

        ast::AccessModifier getAccessModifier() const { return accessModifier; }
        void setAccessModifier(ast::AccessModifier modifier) { accessModifier = modifier; }

        // Unified type information getters and setters
        ::types::UnifiedTypePtr getUnifiedType() const { return unifiedType; }
        void setUnifiedType(::types::UnifiedTypePtr type) { unifiedType = std::move(type); }
        bool hasUnifiedType() const { return unifiedType != nullptr; }

        // MYT-108: annotation accessors mirror MethodDefinition's API.
        const std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>& getAnnotations() const
        {
            return annotations;
        }
        void addAnnotation(std::shared_ptr<ast::nodes::annotations::AnnotationNode> annotation)
        {
            annotations.push_back(std::move(annotation));
        }
        bool hasAnnotation(const std::string& name) const
        {
            for (const auto& a : annotations) if (a && a->getName() == name) return true;
            return false;
        }
        std::shared_ptr<ast::nodes::annotations::AnnotationNode> getAnnotation(const std::string& name) const
        {
            for (const auto& a : annotations) if (a && a->getName() == name) return a;
            return nullptr;
        }

        // Reflection support: get modifier flags as bitmask
        // PUBLIC=1, PRIVATE=2, PROTECTED=4, STATIC=8, FINAL=16
        int getModifierFlags() const {
            int flags = 0;
            switch (accessModifier) {
                case ast::AccessModifier::PUBLIC: flags |= 1; break;
                case ast::AccessModifier::PRIVATE: flags |= 2; break;
                case ast::AccessModifier::PROTECTED: flags |= 4; break;
            }
            if (isStaticField) flags |= 8;
            if (isFinalField) flags |= 16;
            return flags;
        }
    };
}
