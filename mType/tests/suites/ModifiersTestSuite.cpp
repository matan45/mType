#include "ModifiersTestSuite.hpp"
#include <string>
#include <utility>
#include <vector>

namespace tests::testSuite
{
    using namespace testFramework;

    void ModifiersTestSuite::setupTests()
    {
        // ===== PUBLIC MODIFIER TESTS =====
        addOutputVerificationTest("Public Fields - Same Class Access",
                        passPath + "publicFieldsSameClass.mt");
        addOutputVerificationTest("Public Methods - Same Class Access",
                        passPath + "publicMethodsSameClass.mt");
        addOutputVerificationTest("Public Fields - External Access",
                        passPath + "publicFieldsExternal.mt");
        addOutputVerificationTest("Public Methods - External Access",
                        passPath + "publicMethodsExternal.mt");
        addOutputVerificationTest("Public Constructors",
                        passPath + "publicConstructors.mt");
        addOutputVerificationTest("Public Static Members",
                        passPath + "publicStaticMembers.mt");

        // ===== PRIVATE MODIFIER TESTS =====
        addOutputVerificationTest("Private Fields - Same Class Access",
                        passPath + "privateFieldsSameClass.mt");
        addOutputVerificationTest("Private Methods - Same Class Access",
                        passPath + "privateMethodsSameClass.mt");
        addOutputVerificationTest("Private Static Members - Same Class",
                        passPath + "privateStaticSameClass.mt");
        addOutputVerificationTest("Private Constructor - Factory Pattern",
                        passPath + "privateConstructorFactory.mt");

        // ===== PROTECTED MODIFIER TESTS =====
        addOutputVerificationTest("Protected Fields - Same Class Access",
                        passPath + "protectedFieldsSameClass.mt");
        addOutputVerificationTest("Protected Methods - Same Class Access",
                        passPath + "protectedMethodsSameClass.mt");
        addOutputVerificationTest("Protected Members - Subclass Access",
                        passPath + "protectedSubclassAccess.mt");
        addOutputVerificationTest("Protected Static - Inheritance",
                        passPath + "protectedStaticInheritance.mt");

        // ===== DEFAULT MODIFIER TESTS =====
        addOutputVerificationTest("Class Default Modifiers (Private)",
                        passPath + "classDefaultPrivate.mt");
        addOutputVerificationTest("Constructor Default Modifiers (Public)",
                        passPath + "constructorDefaultPublic.mt");
        addOutputVerificationTest("Interface Default Modifiers (Public)",
                        passPath + "interfaceDefaultPublic.mt");

        // ===== MIXED MODIFIER TESTS =====
        addOutputVerificationTest("Mixed Access Modifiers",
                        passPath + "mixedAccessModifiers.mt");
        addOutputVerificationTest("Getter/Setter Pattern",
                        passPath + "getterSetterPattern.mt");
        addOutputVerificationTest("Encapsulation Example",
                        passPath + "encapsulationExample.mt");

        // ===== ERROR TESTS - PRIVATE ACCESS VIOLATIONS =====
        addTestFromFile("Private Field - External Access Violation",
                        errorPath + "privateFieldExternal.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Private Method - External Access Violation",
                        errorPath + "privateMethodExternal.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Private Static Field - External Access",
                        errorPath + "privateStaticFieldExternal.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Private Static Method - External Access",
                        errorPath + "privateStaticMethodExternal.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Private Constructor - External Access",
                        errorPath + "privateConstructorExternal.mt",
                        TestType::ERROR_EXPECTED);

        // ===== ERROR TESTS - PROTECTED ACCESS VIOLATIONS =====
        addTestFromFile("Protected Field - External Access Violation",
                        errorPath + "protectedFieldExternal.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Protected Method - External Access Violation",
                        errorPath + "protectedMethodExternal.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Protected Constructor - External Access",
                        errorPath + "protectedConstructorExternal.mt",
                        TestType::ERROR_EXPECTED);

        // ===== MYT-543: CONSTRUCTOR ACCESS IS CHECKED AT COMPILE TIME =====
        addOutputVerificationTest("MYT-543 Constructor Access Allowed Where The Runtime Allows It",
                        passPath + "constructorAccessCompileTime.mt");
        addTestFromFile("MYT-543 Private Constructor In A Function Never Called",
                        errorPath + "privateConstructorNeverCalled.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access private constructor 'Sealed constructor' of class 'Sealed' from global scope");
        addTestFromFile("MYT-543 Protected Constructor From An Unrelated Class",
                        errorPath + "protectedConstructorFromUnrelatedClass.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access protected constructor 'Base constructor' of class 'Base' from class 'Stranger'");

        // ===== ERROR TESTS - INTERFACE RESTRICTIONS =====
        addTestFromFile("Interface - Private Method Not Allowed",
                        errorPath + "interfacePrivateMethod.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Interface - Protected Method Not Allowed",
                        errorPath + "interfaceProtectedMethod.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Interface - Private Field Not Allowed",
                        errorPath + "interfacePrivateField.mt",
                        TestType::ERROR_EXPECTED);

        // ===== ERROR TESTS - INHERITANCE VIOLATIONS =====
        addTestFromFile("Protected Field - Non-Subclass Access",
                        errorPath + "protectedNonSubclass.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Protected Method - Non-Subclass Access",
                        errorPath + "protectedMethodNonSubclass.mt",
                        TestType::ERROR_EXPECTED);

        // === EDGE CASE TESTS - static final generic init ===
        addOutputVerificationTest("Static Final Generic Init",
                        passPath + "staticFinalGenericInit.mt");

        // === MYT-623: template-method pattern with protected methods ===
        addOutputVerificationTest("MYT-623 Protected Override Called From The Base Class",
                        passPath + "myt623ProtectedOverrideCalledFromBase.mt");
        // control: a sibling subclass still cannot reach the override
        addTestFromFile("MYT-623 Protected Override Not Reachable From A Sibling",
                        errorPath + "myt623ProtectedOverrideFromSibling.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot access protected method 'secret' of class 'Left' from class 'Right'");

        // === MYT-751: the constructor of the parent that a class cannot use ===
        addOutputVerificationTest("MYT-751 Constructors Of The Parent",
                        passPath + "myt751ParentConstructorAccess.mt");
        addMtcRoundTripTest("MYT-751 Constructors Of The Parent (.mtc)",
                        passPath + "myt751ParentConstructorAccess.mt");
        for (const auto& [fixture, message] : std::vector<std::pair<std::string, std::string>>{
                 {"myt751PrivateParentConstructor", "every constructor of 'Base' is private"},
                 {"myt751PrivateParentNoConstructor", "every constructor of 'Base' is private"},
                 {"myt751PrivateParentWithoutArguments", "the constructor of 'Base' without parameters is private"},
                 {"myt751PrivateParentOverload", "Cannot access private constructor"}})
        {
            addTestFromFile("MYT-751 " + fixture, errorPath + fixture + ".mt",
                            TestType::ERROR_EXPECTED, message);
        }
    }
}
