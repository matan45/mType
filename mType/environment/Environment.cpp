#include "Environment.hpp"
#include <cstddef>
#include "../circularDependency/TrueCyclicException.hpp"
#include "../circularDependency/DepthLimitException.hpp"
#include "../validation/builtins/BuiltInAnnotations.hpp"
#include <stdexcept>
#include <utility>
namespace environment
{
    Environment::Environment(
        std::shared_ptr<ClassRegistry> classReg,
        std::shared_ptr<FunctionRegistry> functionReg,
        std::shared_ptr<VariableManager> varMgr,
        std::shared_ptr<ScopeManager> scopeMgr,
        std::shared_ptr<NativeRegistry> nativeReg
    ) : typeCatalog(std::dynamic_pointer_cast<TypeCatalog>(classReg)),
        classRegistry(classReg),
        functionRegistry(functionReg),
        variableManager(varMgr),
        scopeManager(scopeMgr),
        nativeRegistry(nativeReg),
        interfaceRegistry(std::make_shared<runtimeTypes::klass::InterfaceRegistry>()),
        exportRegistry(std::make_shared<ExportRegistry>()),
        annotationRegistry(std::make_shared<AnnotationRegistry>()),
        importEvaluationActive(false),
        importManager(nullptr)
    {
        // Initialize enhanced import dependency detection
        circularDependency::CircularDependencyConfig config;
        config.maxImportDepth = 100; // Allow deeper import chains than generic substitution
        config.enableEarlyDetection = true;
        config.enablePerformanceMetrics = true;

        importDependencyDetector = std::make_shared<circularDependency::CircularDependencyDetector>(config);
    }

    void Environment::initialize()
    {
        if (scopeManager) scopeManager->initialize();
        if (nativeRegistry) nativeRegistry->initialize();
        if (annotationRegistry)
        {
            validation::builtins::BuiltInAnnotations::registerAll(annotationRegistry);
        }
    }

    void Environment::cleanup()
    {
        if (variableManager) variableManager->cleanup();
        if (scopeManager) scopeManager->cleanup();
        if (nativeRegistry) nativeRegistry->cleanup();
    }

    void Environment::resetForRebuild()
    {
        // MYT-540: services drop what they hold for the classes about to go.
        for (const auto& slot : serviceSlots)
        {
            if (slot.hooks.onReset) slot.hooks.onReset();
        }
        if (classRegistry) classRegistry->clearScriptDefinitions();
        if (functionRegistry) functionRegistry->clearAllFunctions();
        if (interfaceRegistry) interfaceRegistry->clear();
        if (exportRegistry) exportRegistry->clearAll();
        if (variableManager) variableManager->cleanup();

        if (scopeManager)
        {
            scopeManager->cleanup();
            scopeManager->initialize();
        }

        importManager = nullptr;

        // Reset circular dependency detector
        auto config = importDependencyDetector->getConfig();
        importDependencyDetector = std::make_shared<circularDependency::CircularDependencyDetector>(config);
    }

    std::shared_ptr<ClassRegistry> Environment::getClassRegistry() const
    {
        return classRegistry;
    }

    std::shared_ptr<TypeCatalog> Environment::getTypeCatalog() const
    {
        return typeCatalog;
    }

    std::shared_ptr<FunctionRegistry> Environment::getFunctionRegistry() const
    {
        return functionRegistry;
    }

    std::shared_ptr<VariableManager> Environment::getVariableManager() const
    {
        return variableManager;
    }

    std::shared_ptr<ScopeManager> Environment::getScopeManager() const
    {
        return scopeManager;
    }


    std::shared_ptr<NativeRegistry> Environment::getNativeRegistry() const
    {
        return nativeRegistry;
    }

    std::shared_ptr<runtimeTypes::klass::InterfaceRegistry> Environment::getInterfaceRegistry() const
    {
        return interfaceRegistry;
    }

    std::shared_ptr<ExportRegistry> Environment::getExportRegistry() const
    {
        return exportRegistry;
    }

    std::shared_ptr<AnnotationRegistry> Environment::getAnnotationRegistry() const
    {
        return annotationRegistry;
    }

    void Environment::registerClass(const std::string& name, std::shared_ptr<ClassDefinition> classDefinition)
    {
        if (classRegistry)
        {
            classRegistry->registerClass(name, classDefinition);
        }
    }

    void Environment::registerFunction(const std::string& name, std::shared_ptr<FunctionDefinition> functionDefinition)
    {
        if (functionRegistry)
        {
            functionRegistry->registerFunction(name, functionDefinition);
        }
    }

    void Environment::declareVariable(const std::string& varName, std::shared_ptr<VariableDefinition> variable)
    {
        if (scopeManager)
        {
            scopeManager->declareVariable(varName, variable);
        }

        // Register in VariableManager for global scope
        if (variableManager && scopeManager && scopeManager->getCurrentScope() == scopeManager->getGlobalScope())
        {
            variableManager->declareVariable(varName, variable);
        }
    }

    std::shared_ptr<ClassDefinition> Environment::findClass(const std::string& name) const
    {
        if (!classRegistry) return nullptr;
        return classRegistry->findClass(name);
    }

    std::shared_ptr<FunctionDefinition> Environment::findFunction(const std::string& name) const
    {
        if (!functionRegistry) return nullptr;
        return functionRegistry->findFunction(name);
    }

    std::shared_ptr<VariableDefinition> Environment::findVariable(const std::string& name) const
    {
        // First check scope manager (for local variables with proper lexical scoping)
        if (scopeManager)
        {
            if (auto var = scopeManager->findVariable(name))
            {
                return var;
            }
        }

        // Then check global variables (accessible from all scopes)
        if (variableManager)
        {
            return variableManager->findVariable(name);
        }

        return nullptr;
    }

    void Environment::registerInterface(const std::string& name,
                                        std::shared_ptr<runtimeTypes::klass::InterfaceDefinition> interfaceDefinition)
    {
        if (interfaceRegistry)
        {
            interfaceRegistry->registerInterface(name, interfaceDefinition);
        }
    }

    std::shared_ptr<runtimeTypes::klass::InterfaceDefinition> Environment::findInterface(const std::string& name) const
    {
        if (!interfaceRegistry) return nullptr;
        return interfaceRegistry->findInterface(name);
    }

    void* Environment::findService(ServiceKey key) const
    {
        for (const auto& slot : serviceSlots)
        {
            if (slot.key == key) return slot.service.get();
        }
        return nullptr;
    }

    void Environment::installService(ServiceKey key, std::shared_ptr<void> service, ServiceHooks hooks)
    {
        if (findService(key))
        {
            throw std::logic_error("Environment::installService: a service is already installed under this key");
        }
        serviceSlots.push_back(ServiceSlot{key, std::move(service), std::move(hooks)});
    }

    bool Environment::removeClass(const std::string& name)
    {
        auto classDef = findClass(name);
        if (!classDef) return false;
        for (const auto& slot : serviceSlots)
        {
            if (slot.hooks.onClassRemoved) slot.hooks.onClassRemoved(*classDef);
        }
        classRegistry->removeItem(name);
        return true;
    }

    bool Environment::removeInterface(const std::string& name)
    {
        if (!interfaceRegistry) return false;
        // MYT-544: services (reflection) drop what they hold of it first.
        if (auto interfaceDef = interfaceRegistry->findInterface(name))
        {
            for (const auto& slot : serviceSlots)
            {
                if (slot.hooks.onInterfaceRemoved) slot.hooks.onInterfaceRemoved(*interfaceDef);
            }
        }
        return interfaceRegistry->removeInterface(name);
    }

    size_t Environment::cleanupUnusedInterfaces()
    {
        if (!interfaceRegistry) return 0;
        bool hooked = false;
        for (const auto& slot : serviceSlots)
        {
            hooked = hooked || static_cast<bool>(slot.hooks.onInterfaceRemoved);
        }
        if (!hooked)
        {
            return interfaceRegistry->cleanupUnusedInterfaces();
        }
        // MYT-544: one at a time, so each removal runs the hooks. The names
        // are taken first: what is unused is decided before anything goes.
        const auto unused = interfaceRegistry->findUnusedInterfaces();
        for (const auto& name : unused)
        {
            removeInterface(name);
        }
        return unused.size();
    }

    std::vector<std::string> Environment::findUnusedInterfaces() const
    {
        if (!interfaceRegistry) return {};
        return interfaceRegistry->findUnusedInterfaces();
    }

    void Environment::enterScope(const std::string& scopeName, ScopeType scopeType)
    {
        if (scopeManager)
        {
            scopeManager->enterScope(scopeName, scopeType);
        }

        // NOTE: We don't notify VariableManager for scope changes as it only handles
        // global variables. All lexical scoping is handled by ScopeManager.
    }

    void Environment::exitScope()
    {
        if (scopeManager)
        {
            scopeManager->exitScope();
        }

        // NOTE: We don't notify VariableManager for scope changes as it only handles
        // global variables. All lexical scoping is handled by ScopeManager.
    }

    std::string Environment::getCurrentScopeName() const
    {
        if (scopeManager)
        {
            return scopeManager->getCurrentScopeName();
        }
        return "unknown";
    }

    std::vector<std::string> Environment::getScopeHierarchy() const
    {
        if (scopeManager)
        {
            return scopeManager->getScopeHierarchy();
        }
        return {};
    }

    size_t Environment::getScopeDepth() const
    {
        if (scopeManager)
        {
            return scopeManager->getScopeDepth();
        }
        return 0;
    }

    bool Environment::isInClass() const
    {
        return scopeManager ? scopeManager->isInClass() : false;
    }

    bool Environment::isInFunction() const
    {
        return scopeManager ? scopeManager->isInFunction() : false;
    }

    bool Environment::isInLoop() const
    {
        return scopeManager ? scopeManager->isInLoop() : false;
    }

    bool Environment::isEvaluatingImport() const
    {
        return importEvaluationActive;
    }

    void Environment::setImportEvaluation(bool active)
    {
        importEvaluationActive = active;
    }

    std::string Environment::getFunctionScopeName() const
    {
        return scopeManager ? scopeManager->getFunctionScopeName() : "";
    }

    void Environment::setImportManager(services::ImportManager* mgr)
    {
        importManager = mgr;
    }

    services::ImportManager* Environment::getImportManager() const
    {
        return importManager;
    }

    bool Environment::wouldCauseCircularImport(const std::string& filePath)
    {
        // Check using enhanced circular dependency detection
        try
        {
            // Temporarily enter the dependency to see if it would cause a cycle
            importDependencyDetector->enterDependency(
                circularDependency::DependencyType::IMPORT_CHAIN,
                filePath,
                "import validation"
            );
            // If no exception, exit immediately and return false
            importDependencyDetector->exitDependency(
                circularDependency::DependencyType::IMPORT_CHAIN,
                filePath
            );
            return false;
        }
        catch (const circularDependency::TrueCyclicException&)
        {
            return true; // True circular dependency
        }
        catch (const circularDependency::DepthLimitException&)
        {
            return true; // Depth limit - treat as circular for safety
        }
    }

    bool Environment::enterImportDependency(const std::string& filePath, const std::string& location)
    {
        return importDependencyDetector->enterDependency(
            circularDependency::DependencyType::IMPORT_CHAIN,
            filePath,
            location
        );
    }

    void Environment::exitImportDependency(const std::string& filePath)
    {
        importDependencyDetector->exitDependency(
            circularDependency::DependencyType::IMPORT_CHAIN,
            filePath
        );
    }

    std::vector<std::string> Environment::getImportDependencyChain() const
    {
        return importDependencyDetector->getDependencyChain(circularDependency::DependencyType::IMPORT_CHAIN);
    }

    void Environment::setImportDependencyConfig(const circularDependency::CircularDependencyConfig& config)
    {
        importDependencyDetector->setConfig(config);
    }

    circularDependency::CircularDependencyConfig Environment::getImportDependencyConfig() const
    {
        return importDependencyDetector->getConfig();
    }
}
