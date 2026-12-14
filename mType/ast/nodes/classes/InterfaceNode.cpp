#include "InterfaceNode.hpp"
#include <cstddef>

namespace ast::nodes::classes
{
    InterfaceNode::InterfaceNode(const std::string& interfaceName, const std::vector<GenericTypeParameter>& generics,
                                 const SourceLocation& loc) : ASTNode(loc), name(interfaceName),
                                                              genericParameters(generics), finalInterface(false), visibility(VisibilityModifier::PUBLIC)
    {
    }

    void InterfaceNode::addMethod(std::unique_ptr<ASTNode> method)
    {
        methods.push_back(std::move(method));
    }

    const std::string& InterfaceNode::getName() const
    {
        return name;
    }

    const std::vector<GenericTypeParameter>& InterfaceNode::getGenericParameters() const
    {
        return genericParameters;
    }

    bool InterfaceNode::isGeneric() const
    {
        return !genericParameters.empty();
    }

    void InterfaceNode::addExtendedInterface(const std::string& interfaceName)
    {
        extendsInterfaces.push_back(interfaceName);
    }

    const std::vector<std::string>& InterfaceNode::getExtendedInterfaces() const
    {
        return extendsInterfaces;
    }

    bool InterfaceNode::extendsInterface(const std::string& interfaceName) const
    {
        for (const auto& extendedInterface : extendsInterfaces)
        {
            if (extendedInterface == interfaceName)
            {
                return true;
            }
        }
        return false;
    }

    std::string InterfaceNode::getFullInterfaceName() const
    {
        if (genericParameters.empty())
        {
            return name;
        }

        std::string fullName = name + "<";
        for (size_t i = 0; i < genericParameters.size(); ++i)
        {
            if (i > 0) fullName += ", ";
            fullName += genericParameters[i].name;
        }
        fullName += ">";
        return fullName;
    }

    const std::vector<std::unique_ptr<ASTNode>>& InterfaceNode::getMethods() const
    {
        return methods;
    }

    bool InterfaceNode::isFinal() const
    {
        return finalInterface;
    }

    void InterfaceNode::setFinal(bool isFinal)
    {
        finalInterface = isFinal;
    }

    VisibilityModifier InterfaceNode::getVisibility() const
    {
        return visibility;
    }

    void InterfaceNode::setVisibility(VisibilityModifier vis)
    {
        visibility = vis;
    }

    const std::vector<std::shared_ptr<annotations::AnnotationNode>>& InterfaceNode::getAnnotations() const
    {
        return annotations;
    }

    void InterfaceNode::addAnnotation(std::shared_ptr<annotations::AnnotationNode> annotation)
    {
        annotations.push_back(std::move(annotation));
    }

    Value InterfaceNode::accept(ASTVisitor<Value>& visitor)
    {
        return visitor.visitInterfaceNode(this);
    }

    std::unique_ptr<ASTNode> InterfaceNode::clone() const
    {
        auto clonedInterface = std::make_unique<InterfaceNode>(name, genericParameters, location);

        // Clone methods
        for (const auto& method : methods) {
            if (method) {
                clonedInterface->addMethod(method->clone());
            }
        }

        // Copy extended interfaces
        for (const auto& extendedInterface : extendsInterfaces) {
            clonedInterface->addExtendedInterface(extendedInterface);
        }

        clonedInterface->setFinal(finalInterface);
        clonedInterface->setVisibility(visibility);
        // Annotation nodes are not changed after parsing; the clone shares them,
        // as the definitions built from this node do.
        for (const auto& annotation : annotations) {
            clonedInterface->addAnnotation(annotation);
        }

        return clonedInterface;
    }
}
