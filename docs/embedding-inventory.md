# Embedding surface inventory

The inventory MYT-485 asks for: every mType function an embedding host (VertexForge, a
plugin, a C++ test) calls, grouped by purpose, and whether it goes through the reflection
core (`mType/reflection/core/`) or reads the runtime directly. MYT-559 filled in the
**fields and reflection** and **plugin ABI** sections. The other sections are headings
MYT-485 still has to fill.

Status words:

- **core**: answered by the reflection core, the same code script-side `lib/reflect`
  uses, so the host and the script cannot disagree.
- **VM**: goes through `VirtualMachine` (calls, field access, construction): the same
  rules as compiled code, but no reflection lookup.
- **direct**: reads registries or object slots itself. A candidate for convergence.

## Fields and reflection

`services::ScriptAPI` (`mType/services/ScriptAPI.hpp`):

| Function | Declared | Implementation | Path |
|---|---|---|---|
| `getClass(value)` | `ScriptAPI.hpp:130` | `ScriptAPI_Reflection.cpp:25` (`ClassMirrors::mirrorOfValue`) | core |
| `classOf(typeName)` | `ScriptAPI.hpp:140` | `ScriptAPI_Reflection.cpp:34` (`TypeMirrorFactory::forName`) | core |
| `getGenericArguments(object)` | `ScriptAPI.hpp:152` | `ScriptAPI_Reflection.cpp:41` | core |
| `findClassesWithAnnotation(name)` | `ScriptAPI.hpp:165` | `ScriptAPI_Reflection.cpp:71` (`ProgramCatalog`) | core |
| `isInstanceOf(value, Class)` | `ScriptAPI.hpp:180` | `ScriptAPI_Reflection.cpp:93` (`Assignability::isInstance`) | core |
| `isInstanceOf(value, typeName)` | `ScriptAPI.hpp:172` | `ScriptAPI_Reflection.cpp:83` (`TypeExecutor::checkInstanceOfByName`, the INSTANCEOF opcode's routine) | VM |
| `getField` / `setField` | `ScriptAPI.hpp:74-75` | `ScriptAPI.cpp:277,295` (`VirtualMachine::getField/setField`) | VM |
| `getStaticField` / `setStaticField` | `ScriptAPI.hpp:80-81` | `ScriptAPI.cpp:197,220` (the set converts the value as `setField` does, `FieldAccessor::convertForStaticStore`) | VM |
| `getVariable` / `setVariable` | `ScriptAPI.hpp` | `ScriptAPI.cpp` (the set converts the value to the variable's declared type as `setField` does, `FieldAccessor::convertForVariable`) | direct |
| `isObjectOfClass(value, name)` | `ScriptAPI.hpp:99` | `ScriptAPI.cpp:332` (exact class-name compare, no subclass) | direct |
| `getObjectClassName(value)` | `ScriptAPI.hpp:100` | `ScriptAPI.cpp:349` | direct |

`api::Class` (`mType/services/api/Class.hpp`) wraps a canonical `Class` mirror; its
introspection goes through `ScriptAPI::callMethod(cls.asValue(), ...)`, so it is **core**.

`services::ScriptInterpreter` (`mType/services/ScriptInterpreter.hpp`):

| Function | Declared | Path |
|---|---|---|
| `getStaticField` / `setStaticField`, `isObjectOfClass`, `getObjectClassName` | `:160-161,171-172` | forward to `ScriptAPI` (see above) |
| `classImplementsInterface(className, interfaceName)` | `:175` | direct (`ScriptInterpreter_Api.cpp:102`, `ClassDefinition::implementsInterface`) |
| `getEnvironment()` / `getVM()` | `:179-180` | hands out the internals; MYT-485 decides what replaces them |

JSON (`mType/json/`, reached by scripts through the `__json_*` natives, `JsonNatives.cpp:18-25`;
VertexForge also includes `json/JsonSerializer.hpp` directly):

| Piece | Path |
|---|---|
| `JsonDeserializer` field tables | core since MYT-559 (`MemberLookup::instanceFields`, statics from `MemberLookup::fields(cls, true)`) |
| `JsonSerializer` | direct: reads the object's slots (`ObjectInstance::getAllFields`), which include dynamic fields |
| Collection (de)serialization | direct, by the stdlib names in `constants/StdlibContract.hpp` (MYT-569); MYT-403 removes the field writes |

## Plugin ABI

`mType/plugin/PluginHostApi.h`, `MTYPE_PLUGIN_ABI_VERSION` 2 (MYT-559 changed no signature,
so no bump). Implementations are in `mType/plugin/PluginHost.cpp`.

| Entry | Declared | Path |
|---|---|---|
| `hasClass` | `:143` | core since MYT-559 (`ProgramCatalog::findClass`): a script's import alias (a name of its file only) and a compiler-internal name do not count |
| `listClasses` | `:153` | core since MYT-559 (`ProgramCatalog::classNames`): what `Library.getClasses` lists |
| `hasFunction` / `listFunctions` | `:144,154` | core since MYT-657 (`ProgramCatalog::hasFunction` / `functionNames`): one byte-order list of functions and natives, internal names left out except `__native__` ones |
| `makeObject` | `:105` | VM (`VirtualMachine::createObject`, no constructor arguments); with no program loaded, a bare instance with no constructor run |
| `objGet` / `objSet` | `:122-123` | VM (`VirtualMachine::getField` / `setField`) since MYT-658: any access level, the instance's own value; a store is refused for an assigned final field and for a value `Field.set` would refuse, and converts as `Field.set` does (`ScriptAPI::getField` / `setField` take the same path) |
| `callFunction` / `callMethod` | `:166,170` | VM (by name) |
| value constructors and inspectors, arrays, `registerFunction`, `raiseError` | `:93-132` | not reflection |

## Event loop

MYT-681. `vm::runtime::VirtualMachine` (`mType/vm/runtime/VirtualMachine.hpp`) and
`runtime::EventLoop` (`mType/runtime/EventLoop.hpp`). None of it uses the reflection core.

| Function | Thread | What a host gets |
|---|---|---|
| `callFunction` / `callMethod` / `callStaticMethod` / `callLambda` of async code | VM | runs up to the first wait, then gives the promise, pending or settled |
| `ensureEventLoop()` / `getEventLoop()` | VM | the loop; the second gives null when there is none yet |
| `EventLoop::tick()` | VM | runs what can run now, never sleeps; true when more can run already |
| `EventLoop::run(LoopBudget)` / `runUntil(done)` | VM | `LoopStatus`: `Drained`, `Stopped` or `BudgetExceeded` |
| `EventLoop::hasWork()` | VM | jobs, timers, network operations, a listening server |
| `EventLoop::stop()` / `post(callback)` | any | ends a run; runs a callback on the thread of the loop |
| `EventLoop::expectCompletion(callback)` | VM | a signal that any thread may call once; until then the loop has work |
| `value::PromiseValue` (`resolve`, `reject`, `markHandled`) | VM | a promise of the host's own, returned by a native |
| `setRejectionHandler(handler)` | VM | every rejection nobody handled; the program goes on |
| `setBlockOnEnabled(bool)` / `isBlockOnEnabled()` | VM | whether `blockOn` may wait; off in a host that calls scripts from its frame loop |
| `setProgramBudget(LoopBudget)`, `services::runToEnd(vm)` (`mType/services/ProgramEnd.hpp`) | VM | runs a whole program to its end, as the command line does |

Tests: `LibraryTestSuite_EventLoop.cpp`, `ScriptApiNativeTestSuite_BlockOn.cpp`. How to use
them: `website/docs/cli/native-interop.md`, "Async Calls".

## Resolved handles

Host handles stay in MYT-408 (methods) and MYT-477 (fields). They reuse
`vm::runtime::utils::ResolvedCallTarget` (`mType/vm/runtime/utils/ResolvedCallTarget.hpp`),
whose `programTag` `VirtualMachine::isCurrent` checks, so a handle resolved before a library
load or unload, a program swap or a rebuild is rejected. The MYT-560 spike
(`docs/spikes/MYT-560-method-handles.md`) records how the reflective binder and those handles
share the override-dispatch rule.

## To do in MYT-485

- Lifecycle
- Native registration
- Calls
- Object construction (beyond `createObject` / `makeObject` above)
- Debugger
- State snapshot
- Project build
